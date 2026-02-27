# makefile for ppmstar

# sources
PROGRAM_OBJS	= main.o rangecoder.o ppmstar.o suffixautomaton.o memorypool.o
PROGRAM		= ppmstar

# setting
CC			= gcc
LD			= gcc
AR			= ar cr
RANLIB			= ranlib
STRIP			= strip
OPTIMIZATION_CFLAGS	= -O2 -finline-functions -funroll-loops
#OPTIMIZATION_CFLAGS	= -O0 -g		# for debugging
#OPTIMIZATION_CFLAGS	= -O0 -g -pg		# for debugging and profiling (gprof)
#OPTIMIZATION_CFLAGS	= -O3 -funroll-loops	# for maximum performance?
#OPTIMIZATION_CFLAGS	= -Os			# for size
WARNING_CFLAGS		= -Wall
OTHER_CFLAGS		= 
CFLAGS			= $(OPTIMIZATION_CFLAGS) $(WARNING_CFLAGS) $(OTHER_CFLAGS)
LDFLAGS			= -s
LIBS			= 

# targets
all: $(PROGRAM)

$(PROGRAM): $(PROGRAM_OBJS)
	$(LD) $(LDFLAGS) -o $@ $(PROGRAM_OBJS) $(LIBS)
	$(STRIP) $@

clean:
	rm -f $(PROGRAM_OBJS) $(PROGRAM)

# dependencies for header files
main.o: ppmstar.h rangecoder.h makefile
rangecoder.o: rangecoder.h makefile
ppmstar.o: ppmstar.h rangecoder.h suffixautomaton.h makefile
suffixautomaton.o: suffixautomaton.h memorypool.h makefile
memorypool.o: memorypool.h makefile