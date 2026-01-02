PLATFORM ?= linux_x86_64


TARGET=libjsn.a
CACHE=.cache
RELEASE=$(CACHE)/release


TEST += $(CACHE)/test.o



all: build


-include config/$(PLATFORM).mk


build: env $(RELEASE)/$(TARGET)


.PHONY: env clean install


LIBS += -lalloc


$(CACHE)/test.o: test/test.c
	$(CC) $(CFLAGS) -c $< -o $@


exec: env $(TEST) $(OBJS) 
	$(CC) $(CFLAGS) $(TEST) $(OBJS) $(LIBS) -o $(RELEASE)/test
	$(RELEASE)/test


install:
	cp -v $(RELEASE)/$(TARGET) $(LIBDIR)/$(TARGET)
	cp -vr src/include/ $(INDIR)


env:
	mkdir -pv $(CACHE)
	mkdir -pv $(RELEASE)


clean: 
	rm -rvf $(CACHE)



