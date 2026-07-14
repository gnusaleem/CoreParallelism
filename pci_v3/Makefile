obj-m += pci_v3.o pci_v3_1.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules
	gcc -c app.c -o app

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
	rm *~ app
