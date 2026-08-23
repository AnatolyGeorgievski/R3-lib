#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

//! GPIO sysfs interface \{
#define UNUSED __attribute__((unused))
int gpio_export(int gpio){
	char buf[64];
	sprintf(buf, "/sys/class/gpio/export");
	int fd = open(buf, O_WRONLY);
	if (fd<0)  return -1;
	int size = sprintf(buf, "%d", gpio);
	size = write(fd, buf, size); 
	close(fd);
	return 0;
}
int gpio_unexport(int gpio){
	char buf[64];
	sprintf(buf, "/sys/class/gpio/unexport");
	int fd = open(buf, O_WRONLY);
	if (fd<0)  return -1;
	int size = sprintf(buf, "%d", gpio);
	size = write(fd, buf, size); 
	close(fd);
	return 0;
}
int gpio_direction(int gpio, int direction){
	char buf[64];
	sprintf(buf, "/sys/class/gpio/gpio%d/direction", gpio);
	int fd = open(buf, O_WRONLY);
	if (fd<0)  return -1;
	int size = sprintf(buf, "%s", direction?"out":"in");
	size = write(fd, buf, size); 
	close(fd);
	return 0;
}
int gpio_write(int gpio, int state){
	char buf[64];
	sprintf(buf, "/sys/class/gpio/gpio%d/value", gpio);
	int fd = open(buf, O_WRONLY);
	if (fd<0)  return -1;
	buf[0] = state?'1':'0';
	int size = write(fd, buf, 1); 
	close(fd);
	return 0;
}
int gpio_status(int gpio){
	char buf[64];
	sprintf(buf, "/sys/class/gpio/gpio%d/value", gpio);
	int fd = open(buf, O_RDONLY);
	if (fd<0)  return -1;
	UNUSED ssize_t res = read(fd, buf, 1);
	close(fd);
	return buf[0]=='1'?1:0;
}
//! \}
