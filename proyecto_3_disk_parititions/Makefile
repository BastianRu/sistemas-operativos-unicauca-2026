CFLAGS = -Wall -Wextra

all: main.o mbr.o gpt.o
	gcc $(CFLAGS) -o listpart main.o mbr.o gpt.o -lm

main.o: main.c mbr.h gpt.h
	gcc $(CFLAGS) -c -o main.o main.c

mbr.o: mbr.c mbr.h
	gcc $(CFLAGS) -c -o mbr.o mbr.c


gpt.o: gpt.c gpt.h mbr.h
	gcc $(CFLAGS) -c -o gpt.o gpt.c


test: all
	./test/run_tests.sh

doc:
	doxygen

clean:
	rm -rf *.o listpart docs


install: all
	sudo cp listpart /usr/local/bin

uninstall:
	sudo rm -f /usr/local/bin/listpart

.PHONY: all test doc clean install uninstall
