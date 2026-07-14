#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include <linux/ioctl.h> 

#define EDU_MAGIC 'e'
#define CALC_FAC _IOWR(EDU_MAGIC, 1, uint32_t)

int main(int argc, char *argv[]) {
	int fd;
	uint32_t num;

	if (argc !=2 ) {
		printf("Usage: %s number to calc\n", argv[0]);
		return -1;
	}

	num = atoi(argv[1]);

	printf("opening the driver node\n");
	fd = open("/dev/my_pci_dev", O_RDWR);
	if (fd < 0) {
		printf("failed to open dev");
		return -1;
	}

	printf("Sending the number %u to PCI Hardware \n", num);

	if (ioctl(fd, CALC_FAC, &num) < 0) {
		printf("failed to send command\n");
		close(fd);
		return -1;
	}

	printf("\nSUCCESS! The hardware returned: %u\n", num);

	close(fd);
	return 0;

}
