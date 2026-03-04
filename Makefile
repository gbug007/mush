CC = gcc
CFLAGS = -g -Wall -pedantic
MAIN = mush2
SUB1 = child
LIB = ~pn-cs357/Given/Mush/include
INCLUDE = ~pn-cs357/Given/Mush/lib64

all: $(MAIN)

$(MAIN): $(MAIN).c $(SUB1).c
	$(CC) -c $(CFLAGS) -I $(LIB) $(MAIN).c $(SUB1).c
	$(CC) $(CFLAGS) -L $(INCLUDE) -o $(MAIN) $(MAIN).o $(SUB1).o -lmush

clean:
	rm -f *.o
	rm -f *.out