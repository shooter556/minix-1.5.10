#include <termios.h>
#include <unistd.h>
#include <errno.h>

int tcgetattr(int fd, struct termios *t)
{
	return ioctl(fd, TCGETS, t);
}

int tcsetattr(int fd, int action, struct termios *t)
{
	switch (action) {
	case TCSANOW:	return ioctl(fd, TCSETS, t);
	case TCSADRAIN:	return ioctl(fd, TCSETSW, t);
	case TCSAFLUSH:	return ioctl(fd, TCSETSF, t);
	}
	errno = EINVAL;
	return -1;
}

int tcsendbreak(int fd, int duration)
{
	return ioctl(fd, TCSBRK, 0);
}

int tcdrain(int fd)
{
	return ioctl(fd, TCSBRK, 1);
}

int tcflush(int fd, int queue)
{
	return ioctl(fd, TCFLSH, queue);
}

int tcflow(int fd, int action)
{
	return ioctl(fd, TCXONC, action);
}

speed_t cfgetospeed(struct termios *t)
{
	return t->c_cflag & CBAUD;
}

speed_t cfgetispeed(struct termios *t)
{
	return t->c_cflag & CBAUD;
}

int cfsetospeed(struct termios *t, speed_t speed)
{
	t->c_cflag = (t->c_cflag & ~CBAUD) | speed;
	return 0;
}

int cfsetispeed(struct termios *t, speed_t speed)
{
	return cfsetospeed(t, speed);
}
