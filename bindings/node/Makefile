NODE_INCLUDE ?= /usr/include/node
codec.node: codec.c
	$(CC) -std=c11 -O2 -Wall -Wextra -shared -fPIC -I$(NODE_INCLUDE) $< $$(pkg-config --cflags --libs xcmplib) -o $@
