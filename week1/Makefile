#target: list of dependencies
#	command to build target from dependencies USE A TAB

all: hello fib times_tables random

hello: hello.c
	gcc hello.c -o hello -Wall -Werror

fib: fib.c
	gcc fib.c -o fib -Wall -Werror

times_tables: times_tables.c
	gcc times_tables.c -o times_tables -Wall -Werror

random: random.c
	gcc random.c -o random -Wall -Werror

hello.class: hello.java
	javac hello.java

clean:
	rm -f fib hello times_tables random hello.class *~