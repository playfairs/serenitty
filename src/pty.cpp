#include <serenitty/pty.hpp>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <system_error>
#include <vector>

#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#if defined(__APPLE__)
#include <util.h>
#else
#include <pty.h>
#endif
#include <termios.h>
#include <sys/wait.h>

using namespace serenitty;

static void throwErrno(const char *what)
{
	throw std::system_error(errno, std::generic_category(), what);
}

Pty::Pty(Pty &&other) noexcept = default;

Pty &Pty::operator=(Pty &&other) noexcept = default;

Pty::Pty(const std::string &path, const std::vector<std::string> &args)
{
	spawn(path, args);
}

Pty::~Pty() noexcept
{
	if (m_masterFd >= 0)
	{
		::close(m_masterFd);
		m_masterFd = -1;
	}
	if (m_childPid > 0)
	{
		int status = 0;
		pid_t r = waitpid(m_childPid, &status, WNOHANG);
		(void)r;
	}
}

int Pty::masterFd() const noexcept
{
	return m_masterFd;
}

pid_t Pty::childPid() const noexcept
{
	return m_childPid;
}

bool Pty::isOpen() const noexcept
{
	return m_masterFd >= 0;
}

ssize_t Pty::writeAll(const char *data, size_t size)
{
	if (m_masterFd < 0)
		return -1;
	size_t total = 0;
	while (total < size)
	{
		ssize_t n = ::write(m_masterFd, data + total, size - total);
		if (n < 0)
		{
			if (errno == EINTR)
				continue;
			return -1;
		}
		total += static_cast<size_t>(n);
	}
	return static_cast<ssize_t>(total);
}

ssize_t Pty::readSome(char *buffer, size_t size)
{
	if (m_masterFd < 0)
		return -1;
	ssize_t n = ::read(m_masterFd, buffer, size);
	if (n < 0 && errno == EAGAIN)
		return 0;
	return n;
}

void Pty::setNonBlocking(bool enable)
{
	if (m_masterFd < 0)
		return;
	int flags = fcntl(m_masterFd, F_GETFL, 0);
	if (flags < 0)
		throwErrno("fcntl(F_GETFL)");
	if (enable)
		flags |= O_NONBLOCK;
	else
		flags &= ~O_NONBLOCK;
	if (fcntl(m_masterFd, F_SETFL, flags) < 0)
		throwErrno("fcntl(F_SETFL)");
}

void Pty::resize(uint16_t rows, uint16_t cols)
{
	if (m_masterFd < 0)
		return;
	struct winsize ws{};
	ws.ws_row = rows;
	ws.ws_col = cols;
	if (ioctl(m_masterFd, TIOCSWINSZ, &ws) < 0)
		throwErrno("ioctl(TIOCSWINSZ)");
}

void Pty::closeMaster() noexcept
{
	if (m_masterFd >= 0)
	{
		::close(m_masterFd);
		m_masterFd = -1;
	}
}

void Pty::spawn(const std::string &path, const std::vector<std::string> &args)
{
	int master = -1;
	termios term{};
	winsize ws{};
	pid_t pid = forkpty(&master, nullptr, &term, &ws);
	if (pid < 0)
		throwErrno("forkpty");
	if (pid == 0)
	{
		std::vector<char *> argv;
		argv.reserve(args.size() + 2);
		argv.push_back(const_cast<char *>(path.c_str()));
		for (const auto &a : args)
			argv.push_back(const_cast<char *>(a.c_str()));
		argv.push_back(nullptr);
		execvp(path.c_str(), argv.data());
		_exit(127);
	}
	m_masterFd = master;
	m_childPid = pid;
	try
	{
		setNonBlocking(true);
	}
	catch (...){}
}
