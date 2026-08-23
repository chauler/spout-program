#ifdef _WIN32
// ============================================================================
// Windows implementation (escapi / DirectShow) - original code, unchanged.
// ============================================================================
#include "ISource.h"
#include "CamSource.h"
#include "Renderer.h"
#include <iostream>
#include "escapi/escapi.h"
#include "tracy/public/tracy/Tracy.hpp"

CamSource::CamSource(std::string name) {
	if (name == "") {
		m_w = 0;
		m_h = 0;
		m_data = nullptr;
		return;
	}

	m_w = 1920;
	m_h = 1080;
	m_data = std::make_unique<int[]>(m_w * m_h);
	m_captureParams = {
		.mTargetBuf = m_data.get(),
		.mWidth = (int)m_w,
		.mHeight = (int)m_h};

	m_deviceID = IDFromDeviceName(name);
	if (m_deviceID != -1) {
		m_open = initCapture(m_deviceID, &m_captureParams);
		doCapture(m_deviceID);
	}
}

CamSource::~CamSource() {
	if (m_deviceID != -1) {
		deinitCapture(m_deviceID);
	}
}

void CamSource::GetNextFrame(GLuint id, GLuint textureTarget) {
	ZoneScoped;
	if (m_deviceID == -1) {
		return;
	}

	while(!isCaptureDone(m_deviceID)) {
		
	}
	if (int error = getCaptureErrorLine(m_deviceID)) {
		std::cout << error << std::endl;
	}

	for (int i = 0; i < m_w * m_h; i++) {
		m_captureParams.mTargetBuf[i] = 
			(m_captureParams.mTargetBuf[i] & 0xff00ff00) | // 
			((m_captureParams.mTargetBuf[i] & 0xff) << 16) | //
			((m_captureParams.mTargetBuf[i] & 0xff0000) >> 16) | //
			0xff000000; //A
	}
	GLCall(glBindTexture(GL_TEXTURE_2D, id));
	GLCall(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, m_w, m_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, m_captureParams.mTargetBuf));
	GLCall(glBindTexture(GL_TEXTURE_2D, 0));
	doCapture(m_deviceID);
	return;
}

void CamSource::SetTargetName(std::string targetName) {
	for (int i = 0; i < countCaptureDevices(); i++) {
		char deviceName[256] = {};
		getCaptureDeviceName(i, deviceName, 256);
		
		//We have a match
		if (!strcmp(targetName.c_str(), deviceName)) {
			//Release existing device if exists, request new device
			if (m_deviceID != -1) {
				deinitCapture(m_deviceID);
			}
			m_deviceID = i;
			m_w = 1920;
			m_h = 1080;
			m_captureParams.mWidth = m_w;
			m_captureParams.mHeight = m_h;
			m_data = std::make_unique<int[]>(m_w * m_h);
			m_captureParams.mTargetBuf = m_data.get();
			m_open = initCapture(m_deviceID, &m_captureParams);
			doCapture(m_deviceID);
			break;
		}
	}
}

std::vector<std::string> CamSource::EnumerateTargets() {
	std::vector<std::string> targets{};
	for (int i = 0; i < countCaptureDevices(); i++) {
		char name[256] = {};
		getCaptureDeviceName(i, name, 256);
		targets.push_back(name);
	}
	return targets;
}

int CamSource::IDFromDeviceName(std::string targetName) {
	for (int i = 0; i < countCaptureDevices(); i++) {
		char deviceName[256] = {};
		getCaptureDeviceName(i, deviceName, 256);
		if (!strcmp(deviceName, targetName.c_str())) {
			return i;
		}
	}
	return -1;
}
#else
// ============================================================================
// Linux implementation (Video4Linux2, mmap streaming)
// ============================================================================
#include "CamSource.h"
#include "Renderer.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <cstring>
#include <iostream>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <linux/videodev2.h>
#include "tracy/public/tracy/Tracy.hpp"

static int xioctl(int fd, unsigned long request, void* arg) {
	int r;
	do { r = ioctl(fd, request, arg); } while (r == -1 && errno == EINTR);
	return r;
}

static bool IsCaptureDevice(const std::string& path) {
	int fd = open(path.c_str(), O_RDWR);
	if (fd == -1) return false;
	v4l2_capability caps{};
	if (xioctl(fd, VIDIOC_QUERYCAP, &caps) == -1) { close(fd); return false; }
	bool ok = caps.capabilities & V4L2_CAP_VIDEO_CAPTURE;
	close(fd);
	return ok;
}

void CamSource::DeinitV4L2() {
	if (m_fd != -1) {
		if (m_streaming) {
			enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
			xioctl(m_fd, VIDIOC_STREAMOFF, &type);
		}
		for (auto& b : m_buffers) munmap(b.start, b.length);
		m_buffers.clear();
		close(m_fd);
		m_fd = -1;
	}
	m_streaming = false;
	m_open = false;
}

CamSource::CamSource(std::string name) {
	if (name.empty()) return;
	SetTargetName(std::move(name));
}

CamSource::~CamSource() {
	DeinitV4L2();
}

void CamSource::GetNextFrame(GLuint id, GLuint textureTarget) {
	ZoneScoped;
	if (m_fd == -1 || !m_open) return;

	v4l2_buffer buf{};
	buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	buf.memory = V4L2_MEMORY_MMAP;
	if (xioctl(m_fd, VIDIOC_DQBUF, &buf) == -1) return;

	GLCall(glBindTexture(textureTarget, id));
	GLCall(glTexImage2D(textureTarget, 0, GL_RGB, m_w, m_h, 0, GL_RGB, GL_UNSIGNED_BYTE, m_buffers[buf.index].start));
	GLCall(glBindTexture(textureTarget, 0));

	xioctl(m_fd, VIDIOC_QBUF, &buf);
}

void CamSource::SetTargetName(std::string targetName) {
	DeinitV4L2();
	m_devPath = targetName;
	m_fd = open(m_devPath.c_str(), O_RDWR);
	if (m_fd == -1) {
		std::cout << "CamSource: failed to open " << m_devPath << std::endl;
		return;
	}

	v4l2_format fmt{};
	fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	fmt.fmt.pix.width = 1920;
	fmt.fmt.pix.height = 1080;
	fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_RGB24;
	if (xioctl(m_fd, VIDIOC_S_FMT, &fmt) == -1) {
		std::cout << "CamSource: S_FMT failed on " << m_devPath << std::endl;
		DeinitV4L2();
		return;
	}
	m_w = fmt.fmt.pix.width;
	m_h = fmt.fmt.pix.height;

	v4l2_requestbuffers req{};
	req.count = 4;
	req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	req.memory = V4L2_MEMORY_MMAP;
	if (xioctl(m_fd, VIDIOC_REQBUFS, &req) == -1 || req.count < 2) {
		std::cout << "CamSource: REQBUFS failed on " << m_devPath << std::endl;
		DeinitV4L2();
		return;
	}
	for (unsigned int i = 0; i < req.count; i++) {
		v4l2_buffer b{};
		b.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		b.memory = V4L2_MEMORY_MMAP;
		b.index = i;
		if (xioctl(m_fd, VIDIOC_QUERYBUF, &b) == -1) { DeinitV4L2(); return; }
		V4L2Buffer nb{};
		nb.length = b.length;
		nb.start = mmap(nullptr, b.length, PROT_READ | PROT_WRITE, MAP_SHARED, m_fd, b.m.offset);
		if (nb.start == MAP_FAILED) { DeinitV4L2(); return; }
		m_buffers.push_back(nb);
		xioctl(m_fd, VIDIOC_QBUF, &b);
	}
	enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (xioctl(m_fd, VIDIOC_STREAMON, &type) == -1) { DeinitV4L2(); return; }
	m_streaming = true;
	m_open = true;
}

std::vector<std::string> CamSource::EnumerateTargets() {
	std::vector<std::string> targets;
	for (int i = 0; i < 32; i++) {
		std::string path = "/dev/video" + std::to_string(i);
		if (access(path.c_str(), F_OK) != 0) continue;
		if (IsCaptureDevice(path)) targets.push_back(path);
	}
	return targets;
}

int CamSource::IDFromDeviceName(std::string targetName) {
	// Legacy helper; Linux path resolves devices by path in SetTargetName.
	return targetName.rfind("/dev/video", 0) == 0 ? 0 : -1;
}
#endif
