#pragma once
#include <string>
#include <vector>
#include "IOutput.h"
#ifdef _WIN32
#include "softcam.h"
#endif

namespace SpoutEffects {
	class VirtualCamera : public IOutput {
	public:
		VirtualCamera(std::string name);
		~VirtualCamera() override;
		void SendTexture(unsigned int id, unsigned int width, unsigned int height) override;
		void SetTargetName(const std::string&) override;
		std::string GetTargetName() const override;
	private:
#ifdef _WIN32
		int ExecSoftcamInstaller(const std::string& args);
		int RegisterSoftcam(const std::string name = "\"DirectShow Softcam\"");
		int DeregisterSoftcam();

		scCamera m_camera;
		std::vector<unsigned char> m_convertedData;
#endif
		std::vector<unsigned char> m_data;
		std::string m_name;
		int m_w = 0, m_h = 0;
#ifndef _WIN32
		int m_fd = -1;
		std::vector<unsigned char> m_rgb;
#endif
	};
}
