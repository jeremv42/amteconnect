#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <winsock.h>
#pragma comment(lib, "Ws2_32.lib")

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "MemoryPatch.hpp"

// 6 chars max
std::string SERVER_NAME = "Amtenael";

static bool patch_game_memory(HANDLE hProcess, Patch patchs)
{
	LoadPatchs(patchs);
	auto patched = false;
	for (auto patch : MemoryPatch::patchs) {
		auto applied = bool(patch->Apply(hProcess));
		std::cerr << patch->GetName() << ": " << (applied ? "OK" : "KO") << std::endl;
		patched = applied || patched;
	}
	return patched;
}
static bool LaunchDaoc(char const *gamepath, char const *cmd, Patch patchs)
{
	STARTUPINFOA startup = { 0 };
	PROCESS_INFORMATION process = { 0 };
	SetLastError(0);
	SetCurrentDirectoryA(gamepath);

	char command[1024];
	strcpy_s(command, cmd);
	if (!CreateProcessA(
		nullptr,
		command,
		nullptr,
		nullptr,
		false,
		0, // CREATE_SUSPENDED,
		nullptr,
		gamepath,
		&startup,
		&process
	))
		return false;
	SuspendThread(process.hThread);

	if (!patch_game_memory(process.hProcess, patchs))
	{
		ResumeThread(process.hThread);
		// TerminateProcess(process.hProcess, 1);
		CloseHandle(process.hProcess);
		CloseHandle(process.hThread);
		return false;
	}

	Sleep(200);
	ResumeThread(process.hThread);
	CloseHandle(process.hProcess);
	CloseHandle(process.hThread);
	return true;
}

extern "C" __declspec(dllexport) int main(int ac, char const *const *av)
{
	uint32_t patches = uint32_t(Patch::DisableUILog);
	int serverId = 42;
	std::string gameDllPath = "./game.dll";
	std::string hostPort = "127.0.0.1:10300";
	std::string account = "";
	std::string password = "";
	std::string character = "";
	std::string realm = "";

	// Parse flags (any order) and collect positional args
	std::vector<const char*> positional;
	for (int i = 1; i < ac; ++i)
	{
		if (std::strcmp(av[i], "-l") == 0)
			patches ^= uint32_t(Patch::DisableUILog);
		else if (std::strcmp(av[i], "-s") == 0 && i + 1 < ac)
			serverId = atoi(av[++i]);
		else if (std::strcmp(av[i], "-n") == 0 && i + 1 < ac)
			SERVER_NAME = av[++i];
		else
			positional.push_back(av[i]);
	}

	if (positional.size() < 4)
	{
		std::cerr << "Usage: " << av[0] << " [-l] [-s server_id] [-n servername] game.dll host:port account password [character name] [character realm]" << std::endl;
		std::cerr << "\t-l\tdisable uilog patch (ui.log freeze the game when it loads)\n";
		std::cerr << "\t-s id\tset server id (default to 42)\n";
		std::cerr << "\t-n name\tset server name (default to \"" << SERVER_NAME << "\", less than 9 characters)\n";
		return 1;
	}

	gameDllPath = positional[0];
	hostPort    = positional[1];
	account     = positional[2];
	password    = positional[3];
	character   = positional.size() > 4 ? positional[4] : "";
	realm       = positional.size() > 5 ? positional[5] : "";

	auto idx = hostPort.find(':');
	std::string host = hostPort.substr(0, idx);
	std::string port = hostPort.substr(idx + 1, hostPort.size() - 1 - idx);
	WSADATA wsaData;
	WSAStartup(MAKEWORD(2, 2), &wsaData);
	auto hostent = gethostbyname(host.c_str());
	if (hostent == nullptr)
	{
		std::cerr << "Can't resolve name \"" << host << "\"" << std::endl;
		return 1;
	}
	host = inet_ntoa(**((struct in_addr **)hostent->h_addr_list));
	WSACleanup();

	auto gamePath = std::filesystem::path(gameDllPath).parent_path().string();
	auto gameDll = std::filesystem::path(gameDllPath).filename().string();

	std::string cmd = gameDll + " " + host + " " + port + " " + std::to_string(serverId) + " " + account + " " + password + " " + character + " " + realm;

	if ((gamePath.c_str()) == 0 || gamePath.length() == 0)
		gamePath = ".";

	std::cerr << gamePath << std::endl;
	std::cerr << cmd << std::endl;

	if (!LaunchDaoc(gamePath.c_str(), cmd.c_str(), Patch(patches)))
	{
		auto lastError = GetLastError();
		char msg[1025];
		auto cnt = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, nullptr, lastError, 0, msg, 1024, nullptr);
		msg[cnt] = 0;
		msg[1024] = 0;
		std::cerr << "Can't launch DAOC: unknown error (error: 0x" << std::hex << lastError << ", " << msg <<  ")" << std::endl;
		return 1;
	}

}
