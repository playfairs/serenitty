
#include <serenitty/pty.hpp>

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <poll.h>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

#include <serenitty/window.hpp>

#include <serenitty/screen.hpp>
#include <serenitty/parser.hpp>

int main()
{
	using namespace serenitty;
	std::vector<std::string> args;
	const char *shell = getenv("SHELL");
	std::string path = shell ? shell : "/bin/sh";
	try
	{
		pid_t forked = fork();
		if (forked < 0)
			return 1;
		if (forked > 0)
		{
			return 0;
		}
		setsid();

		Pty p(path, args);
		int master = p.masterFd();
		if (master < 0)
			return 1;


		Window window(24, 80);
		window.run(master);
	}
	catch (...)
	{
	}
	return 0;
}
