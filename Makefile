CC=gcc -Wall -lssl -lcrypto
DIR=$(CURDIR)
export

.PHONY: clean test reset subject

all: dirs bin/EDclient/client bin/EDserver/server
client: dirs bin/EDclient/client
server: dirs bin/EDserver/server

dirs: 
	mkdir -p bin
	mkdir -p bin/EDclient
	mkdir -p bin/EDserver
	mkdir -p ulib
	mkdir -p ulib/server
	mkdir -p ulib/client
	mkdir -p uinclude

	@# in the following lines, $@ denotes the current target

ulib/communication.o: uinclude/communication.h usrc/communication.c
	$(CC) -c -o $@ usrc/communication.c

ulib/server/put.o: uinclude/server/put.h usrc/server/put.c
	$(CC) -c -o $@ usrc/server/put.c

ulib/server/rm.o: uinclude/server/rm.h usrc/server/rm.c
	$(CC) -c -o $@ usrc/server/rm.c

ulib/server/cp.o: uinclude/server/cp.h usrc/server/cp.c
	$(CC) -c -o $@ usrc/server/cp.c

ulib/server/get.o: uinclude/server/cp.h usrc/server/get.c
	$(CC) -c -o $@ usrc/server/get.c

ulib/server/ls.o: uinclude/server/ls.h usrc/server/ls.c
	$(CC) -c -o $@ usrc/server/ls.c

ulib/server/cat.o: uinclude/server/cat.h usrc/server/cat.c
	$(CC) -c -o $@ usrc/server/cat.c


ulib/server/cipher.o: uinclude/server/cipher.h usrc/server/cipher.c
	$(CC) -c -o $@ usrc/server/cipher.c

ulib/server/utils.o: uinclude/server/utils.h usrc/server/utils.c
	$(CC) -c -o $@ usrc/server/utils.c

ulib/client/make_cmd.o: uinclude/client/make_cmd.h usrc/client/make_cmd.c
	$(CC) -c -o $@ usrc/client/make_cmd.c

ulib/client/rmc.o: uinclude/client/rmc.h usrc/client/rmc.c
	$(CC) -c -o $@ usrc/client/rmc.c

ulib/client/getc.o: uinclude/client/getc.h usrc/client/getc.c
	$(CC) -c -o $@ usrc/client/getc.c

ulib/client/lsc.o: uinclude/client/lsc.h usrc/client/lsc.c
	$(CC) -c -o $@ usrc/client/lsc.c

ulib/client/cpc.o: uinclude/client/cpc.h usrc/client/cpc.c
	$(CC) -c -o $@ usrc/client/cpc.c

ulib/client/putc.o: uinclude/client/putc.h usrc/client/putc.c
	$(CC) -c -o $@ usrc/client/putc.c

ulib/client/catc.o: uinclude/client/catc.h usrc/client/catc.c
	$(CC) -c -o $@ usrc/client/catc.c

ulib/client/analyze_cmd.o: uinclude/client/analyze_cmd.h usrc/client/analyze_cmd.c
	$(CC) -c -o $@ usrc/client/analyze_cmd.c

ulib/student_client.o: include/student_client.h usrc/student_client.c
	$(CC) -c -o $@ usrc/student_client.c

ulib/student_server.o: include/student_server.h usrc/student_server.c
	$(CC) -c -o $@ usrc/student_server.c

bin/EDclient/client: lib/nettools.o lib/utilities.o ulib/student_client.o ulib/communication.o lib/client.o ulib/client/make_cmd.o ulib/client/rmc.o ulib/client/putc.o ulib/client/cpc.o ulib/client/getc.o ulib/client/lsc.o ulib/client/catc.o ulib/client/analyze_cmd.o
	$(CC) -o $@ lib/nettools.o lib/utilities.o ulib/student_client.o ulib/communication.o lib/client.o ulib/client/make_cmd.o ulib/client/rmc.o ulib/client/putc.o ulib/client/cpc.o ulib/client/getc.o ulib/client/lsc.o ulib/client/catc.o ulib/client/analyze_cmd.o
	ln -f $@ bin/

bin/EDserver/server: lib/nettools.o ulib/student_server.o ulib/communication.o ulib/server/put.o ulib/server/rm.o ulib/server/cp.o ulib/server/cat.o ulib/server/get.o lib/server.o ulib/server/ls.o ulib/server/cipher.o ulib/server/utils.o
	$(CC) -o $@ lib/nettools.o ulib/student_server.o ulib/communication.o lib/server.o ulib/server/rm.o ulib/server/cp.o ulib/server/cat.o ulib/server/get.o ulib/server/put.o ulib/server/ls.o ulib/server/cipher.o ulib/server/utils.o -lssl -lcrypto
	ln -f $@ bin/

clean:
	if [ -d ./tests ]; then \
		$(MAKE) clean -C tests/ ; \
	fi
	rm -f bin/EDserver/server bin/EDclient/client ulib/*.o ulib/server/*.o ulib/client/*.o bin/server bin/client

reset:
	if [ -f ./bin/EDserver/server ]; then \
		cp bin/EDserver/server reset/EDserver/server; \
	fi
	if [ -f ./bin/EDclient/client ]; then \
		cp bin/EDclient/client reset/EDclient/client; \
	fi
	rm -rf bin/EDclient/* bin/EDserver/*
	cp -r reset/EDserver/* bin/EDserver/
	cp reset/EDclient/* bin/EDclient/
	rm -rf reset/EDserver/server reset/EDclient/client

test: all
	$(MAKE) test -C tests/

