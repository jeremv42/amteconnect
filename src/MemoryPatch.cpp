#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include "MemoryPatch.hpp"

bool MatchSignature(std::vector<int> const& signature, std::vector<uint8_t> const& memory, size_t idx)
{
	for (size_t i = 0; i < signature.size(); ++i)
		if (signature[i] != -1 && memory[idx + i] != (uint8_t)signature[i])
			return false;
	return true;
}

int FindSignature(std::vector<int> const& signature, std::vector<uint8_t> const& memory)
{
	for (size_t idx = 0; idx < (memory.size() - signature.size()); ++idx)
		if (MatchSignature(signature, memory, idx))
			return int(idx);
	return -1;
}

class BasicMemoryPatcher : public MemoryPatch
{
public:
	virtual void* GetBaseAddress() const = 0;
	virtual std::size_t GetMaxLengthSearch() const { return 0x4000; }
	virtual std::vector<int> GetSignature() const = 0;
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const = 0;

	virtual void* Apply(HANDLE process) const
	{
		auto memory = std::vector<uint8_t>(GetMaxLengthSearch());
		SIZE_T baseRead = 0;
		auto baseAddr = GetBaseAddress();
		if (!::ReadProcessMemory(process, baseAddr, memory.data(), GetMaxLengthSearch(), &baseRead)) {
			std::cerr << "ReadProcessMemory failed" << std::endl;
			return nullptr;
		}

		auto idx = FindSignature(GetSignature(), memory);
		if (idx == -1) {
			std::cerr << "FindSignature failed" << std::endl;
			return nullptr;
		}
		auto addr = (char*)baseAddr + idx;

		for (auto const& it : GetNewValues())
		{
			DWORD oldProtect;
			SIZE_T written;
			if (!::VirtualProtectEx(process, addr + it.first, it.second.size(), PAGE_READWRITE, &oldProtect)) {
				std::cerr << "VirtualProtectEx failed" << std::endl;
				return nullptr;
			}
			if (!::WriteProcessMemory(process, addr + it.first, it.second.data(), it.second.size(), &written)) {
				std::cerr << "WriteProcessMemory failed" << std::endl;
				return nullptr;
			}
			if (!::VirtualProtectEx(process, addr + it.first, it.second.size(), oldProtect, &oldProtect)) {
				std::cerr << "VirtualProtectEx failed" << std::endl;
				return nullptr;
			}
		}

		return addr;
	}
};


class DisableEncryption1115 : public BasicMemoryPatcher
{
public:
	virtual std::string GetName() const { return "DisableEncryption1115"; };
	virtual void* GetBaseAddress() const { return (void*)0x00410000; }
	virtual std::vector<int> GetSignature() const
	{
		auto any = -1;
		return std::vector<int> {
			0x8D, 0x45, any, /* lea 3 */
				any, any, any, /* push, push 3 */
				0xC7, 0x05, any, any, any, 0x01, 0x02, 0x00, 0x00, 0x00, /* mov 10 */
				0xE8, any, any, 0x01, 0x00, /* call 5 */
				0x59, /* pop 1 */
				0xC7, 0x05, any, any, any, 0x01, 0x03, 0x00, 0x00, 0x00 /* mov 10 */
		};
	}
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const
	{
		return std::map<int, std::vector<uint8_t>>
		{
			{ 16, { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 } },
			{ 28, { 0x01 } },
		};
	}
};
class DisableEncryption1125 : public BasicMemoryPatcher
{
public:
	virtual std::string GetName() const { return "DisableEncryption1125"; };
	virtual void* GetBaseAddress() const { return (void*)0x00410000; }
	virtual std::vector<int> GetSignature() const
	{
		auto any = -1;
		return std::vector<int> {
			0x50, // push EAX
				0xC7, 0x05, any, any, any, any, 0x02, 0x00, 0x00, 0x00, // mov *encryptionState, 0x00000002
				0xE8, any, any, any, any, // call sendCryptKeyRequestPacket
				0x33, 0xdb, // xor EBX,EBX
				0x59, // pop ECX
				0xC7, 0x05, any, any, any, any, 0x03, 0x00, 0x00, 0x00, // mov *encryptionState, 0x00000003
		};
	}
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const
	{
		return std::map<int, std::vector<uint8_t>>
		{
			{ 7, { 0x01 } },
			{ 25, { 0x01 } },
		};
	}
};
class DisableEncryption1126 : public BasicMemoryPatcher
{
public:
	virtual std::string GetName() const { return "DisableEncryption1126"; };
	virtual void* GetBaseAddress() const { return (void*)0x00410000; }
		virtual std::vector<int> GetSignature() const
	{
		auto any = -1;
		return std::vector<int> {
			0x50, // push EAX
				0xC7, 0x05, any, any, any, any, 0x02, 0x00, 0x00, 0x00, // mov *encryptionState, 0x00000002
				0xE8, any, any, any, any, // call sendCryptKeyRequestPacket
				0x59, // pop ECX
				0xC7, 0x05, any, any, any, any, 0x03, 0x00, 0x00, 0x00, // mov *encryptionState, 0x00000003
		};
	}
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const
	{
		return std::map<int, std::vector<uint8_t>>
		{
			{ 7, { 0x01 } },
			{ 23, { 0x01 } },
		};
	}
};

class AppDataFolderName1 : public BasicMemoryPatcher
{
public:
	virtual std::string GetName() const { return "AppDataFolderName1"; };
	virtual void* GetBaseAddress() const { return (void*)0x00900000; }
	virtual std::size_t GetMaxLengthSearch() const { return 0x100000; }
	virtual std::vector<int> GetSignature() const
	{
		auto any = -1;
		return std::vector<int> {
			'L', 'o', 't', 'M', 0, 0, 0,
		};
	}
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const
	{
		std::vector<uint8_t> name;
		for (auto i = 0; SERVER_NAME[i] && i < 6; ++i)
			name.push_back(SERVER_NAME[i]);
		name.push_back(0);
		return std::map<int, std::vector<uint8_t>>
		{
			{ 0, name },
		};
	}
};
class AppDataFolderName2 : public BasicMemoryPatcher
{
public:
	virtual std::string GetName() const { return "AppDataFolderName2"; };
	virtual void* GetBaseAddress() const { return (void*)0x00440000; }
	virtual std::size_t GetMaxLengthSearch() const { return 0x20000; }
	virtual std::vector<int> GetSignature() const
	{
		auto any = -1;
		return std::vector<int> {
			0xBE, any, any, any, any, // mov esi, XXX
				0x8D, 0x7D, any, // lea edi, X
				0xA5, // mov ...
				0xA4, // mov ...
				0xEB, any, // jmp X
		};
	}
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const
	{
		return std::map<int, std::vector<uint8_t>>
		{
			{ 9, { 0xA5 } },
		};
	}
};

class DelveFileName : public BasicMemoryPatcher
{
public:
	virtual std::string GetName() const { return "DelveFileName"; };
	virtual void* GetBaseAddress() const { return (void*)0x00940000; }
	virtual std::size_t GetMaxLengthSearch() const { return 0x100000; }
	virtual std::vector<int> GetSignature() const
	{
		auto any = -1;
		return std::vector<int> {
			'd', 'e', 'l', 'v', 'e', '.', 't', 'x', 't', 0,
		};
	}
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const
	{
		return std::map<int, std::vector<uint8_t>>
		{
			{ 0, { (uint8_t)SERVER_NAME[0], (uint8_t)SERVER_NAME[1], (uint8_t)SERVER_NAME[2], (uint8_t)SERVER_NAME[3], (uint8_t)SERVER_NAME[4], (uint8_t)SERVER_NAME[5], 'd', '.', 't', 'x', 't', 0, } },
		};
	}
};

class LoadingText : public BasicMemoryPatcher
{
public:
	virtual std::string GetName() const { return "LoadingText"; };
	virtual void* GetBaseAddress() const { return (void*)0x00940000; }
	virtual std::size_t GetMaxLengthSearch() const { return 0x100000; }
	virtual std::vector<int> GetSignature() const
	{
		auto any = -1;
		return std::vector<int> {
			' ', 'L', 'o', 'a', 'd', 'i', 'n', 'g', ' ', 0,
		};
	}
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const
	{
		std::vector<uint8_t> name;
		name.push_back(' ');
		for (auto i = 0; SERVER_NAME[i] && i < 9; ++i)
			name.push_back(SERVER_NAME[i]);
		name.push_back('\n');
		name.push_back(0);
		return std::map<int, std::vector<uint8_t>>
		{
			{ 0, name },
		};
	}
};

class DisableUILog : public BasicMemoryPatcher
{
public:
	virtual std::string GetName() const { return "DisableUILog"; };
	virtual void* GetBaseAddress() const { return (void*)0x004c0000; }
	virtual std::size_t GetMaxLengthSearch() const { return 0x00100000; }
	virtual std::vector<int> GetSignature() const
	{
		auto any = -1;
		return std::vector<int> {
			0x57, // push EDI
			0x6a, 0x1e, // push 0x1e
			0x68, any, any, any, any, // push DAT_...
			0x68, any, any, any, any, // push DAT_...
			0xe8, any, any, any, any, // call open file
		};
	}
	virtual std::map<int, std::vector<uint8_t>> GetNewValues() const
	{
		return std::map<int, std::vector<uint8_t>>
		{
			{ 0, { 0xc3 } }, // ret
		};
	}
};


std::list<MemoryPatch*> MemoryPatch::patchs = std::list<MemoryPatch*>
{
};

void LoadPatchs(Patch patchs)
{
	for (auto p : MemoryPatch::patchs)
		delete p;

	MemoryPatch::patchs = std::list<MemoryPatch*>{
		new DisableEncryption1115(),
		new DisableEncryption1125(),
		new DisableEncryption1126(),
		new AppDataFolderName1(),
		new AppDataFolderName2(),
		new DelveFileName(),
	};

	auto p = (uint32_t)patchs;
	if (p & (uint32_t)Patch::LoadingScreen)
		MemoryPatch::patchs.push_back(new LoadingText());
	if (p & (uint32_t)Patch::DisableUILog)
		MemoryPatch::patchs.push_back(new DisableUILog());
}
