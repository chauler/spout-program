#pragma once
#include <vector>
#include <string>
#include <memory>
#include "ISource.h"
#ifdef _WIN32
#include "escapi/escapi.h"
#endif

class CamSource : public ISource {
public:
	CamSource(std::string name = "");
	~CamSource();
	void GetNextFrame(GLuint id, GLuint textureTarget) override;
	void SetTargetName(std::string) override;
	std::vector<std::string> EnumerateTargets() override;
private:
	int IDFromDeviceName(std::string);
	bool m_open = false;
	std::unique_ptr<int[]> m_data = nullptr;
#ifdef _WIN32
	SimpleCapParams m_captureParams;
	int m_deviceID = -1;
#else
	// v4l2 state (see CamSource.cpp)
	int m_fd = -1;
	std::string m_devPath;
	struct V4L2Buffer {
		void* start = nullptr;
		size_t length = 0;
	};
	std::vector<V4L2Buffer> m_buffers;
	bool m_streaming = false;
	void DeinitV4L2();
#endif
};
