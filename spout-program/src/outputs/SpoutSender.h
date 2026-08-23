#pragma once
#include <string>
#include <memory>
#include "IOutput.h"
#ifdef _WIN32
#include <SpoutGL\SpoutSender.h>
#endif

namespace SpoutEffects {
	class SpoutSender: public IOutput {
	public:
		SpoutSender(const std::string&);
		~SpoutSender();
		void SendTexture(unsigned int textureID, unsigned int width, unsigned int height) override;
		void SetTargetName(const std::string& name) override;
		std::string GetTargetName() const override;
	private:
#ifdef _WIN32
		std::unique_ptr<::SpoutSender> m_sender;
#else
		std::string m_name;
#endif
	};
}
