#ifdef _WIN32
// ============================================================================
// Windows implementation (SpoutGL) - original code, unchanged.
// ============================================================================
#include <memory>
#include <GL\glew.h>
#include "SpoutSender.h"

SpoutEffects::SpoutSender::SpoutSender(const std::string& name) : m_sender(new ::SpoutSender()) {
	SetTargetName(name.c_str());
}

SpoutEffects::SpoutSender::~SpoutSender() {
	m_sender->ReleaseSender();
}

void SpoutEffects::SpoutSender::SendTexture(unsigned int textureID, unsigned int width, unsigned int height) {
	m_sender->SendTexture(textureID, GL_TEXTURE_2D, width, height);
}

void SpoutEffects::SpoutSender::SetTargetName(const std::string& name) {
	m_sender->ReleaseSender();
	m_sender = std::make_unique<::SpoutSender>();
	m_sender->SetSenderName(name.c_str());
}

std::string SpoutEffects::SpoutSender::GetTargetName() const {
	return m_sender->GetName();
}
#else
// ============================================================================
// Linux: Spout is Windows-only. No-op stub keeps the pipeline selectable
// but inert. (A practical Linux substitute for inter-app video is NDI.)
// ============================================================================
#include "SpoutSender.h"

namespace SpoutEffects {
	SpoutSender::SpoutSender(const std::string& name) : m_name(name) {}
	SpoutSender::~SpoutSender() = default;
	void SpoutSender::SendTexture(unsigned int, unsigned int, unsigned int) {}
	void SpoutSender::SetTargetName(const std::string& name) { m_name = name; }
	std::string SpoutSender::GetTargetName() const { return m_name; }
}
#endif
