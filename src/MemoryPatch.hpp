#ifndef MEMORYPATCH_HPP
#define MEMORYPATCH_HPP

#include <functional>
#include <list>

extern std::string SERVER_NAME;

enum class Patch : uint32_t
{
	LoadingScreen = 0x01,
	DisableUILog = 0x02,
};

class MemoryPatch
{
public:
	static std::list<MemoryPatch*> patchs;

	virtual std::string GetName() const = 0;
	virtual void* Apply(HANDLE process) const = 0;

	virtual ~MemoryPatch() {}
};

// Helpers
bool MatchSignature(std::vector<int> const& signature, std::vector<uint8_t> const& memory, size_t idx);
int FindSignature(std::vector<int> const& signature, std::vector<uint8_t> const& memory);
void LoadPatchs(Patch patches);

struct RAII
{
	std::function<void()> _func;
	RAII(std::function<void()>&& func) : _func(func) {}
	~RAII() { _func(); }
};

#endif
