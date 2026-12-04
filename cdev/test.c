#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main(void)
{
	int fd;
	char buf[32] = {0};
	ssize_t ret;

	fd = open("/dev/virtual_c_device", O_RDWR);
	if (fd < 0) {
		perror("open");
		return 1;
	}

	ret = write(fd, "Hello", 5);
	printf("First write: %zd bytes\n", ret);

	ret = write(fd, "World", 5);
	printf("Second write: %zd bytes\n", ret);

	//lseek(fd, 0, SEEK_SET);

	ret = read(fd, buf, 5);
	printf("read: %zd bytes, data: %.*s\n", ret, (int)ret, buf);

	ret = read(fd, buf, sizeof(buf));
	printf("read: %zd bytes, data: %.*s\n", ret, (int)ret, buf);

	ret = read(fd, buf, sizeof(buf));
	printf("read EOF: %zd bytes\n", ret);

	close(fd);
	return 0;
}
