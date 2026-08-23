#pragma once
#include <string>
#include "ISource.h"
#ifdef _WIN32
#include <SpoutLibrary/SpoutLibrary.h>
#endif

class SpoutSource : public ISource {
public:
	SpoutSource(std::string name = "");
	~SpoutSource();
	void GetNextFrame(GLuint id, GLuint textureTarget) override;
	void SetTargetName(std::string) override;
	std::vector<std::string> EnumerateTargets() override;
private:
#ifdef _WIN32
	SPOUTLIBRARY* m_receiver = nullptr;
#endif
};
