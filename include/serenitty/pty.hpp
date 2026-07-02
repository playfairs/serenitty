#ifndef SERENITTY_PTY_HPP
#define SERENITTY_PTY_HPP

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <sys/types.h>

namespace serenitty
{
class Pty
{
public:
	struct Size
	{
		uint16_t rows;
		uint16_t cols;
	};

	Pty() = delete;
	Pty(const std::string &path, const std::vector<std::string> &args);
	~Pty() noexcept;

	Pty(Pty &&) noexcept;
	Pty &operator=(Pty &&) noexcept;

	int masterFd() const noexcept;
	pid_t childPid() const noexcept;

	bool isOpen() const noexcept;

	ssize_t writeAll(const char *data, size_t size);
	ssize_t readSome(char *buffer, size_t size);

	void setNonBlocking(bool enable);
	void resize(uint16_t rows, uint16_t cols);

	void closeMaster() noexcept;

private:
	int m_masterFd{-1};
	pid_t m_childPid{-1};

	void spawn(const std::string &path, const std::vector<std::string> &args);
};

}

#endif
