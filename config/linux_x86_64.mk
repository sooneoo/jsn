INDIR = /usr/local/include
LIBDIR = /usr/local/lib


CC=gcc
CFLAGS += -Wall 
CFLAGS += -Wextra 
CFLAGS += -pedantic 
CFLAGS += -O3
CFLAGS += -g
CFLAGS += -Isrc/include


OBJS += $(CACHE)/jsn.o


$(CACHE)/jsn.o: src/jsn/jsn.c
	$(CC) $(CFLAGS) -c $< -o $@


$(RELEASE)/$(TARGET): $(OBJS)
	ar -crs $(RELEASE)/$(TARGET) $(OBJS)


