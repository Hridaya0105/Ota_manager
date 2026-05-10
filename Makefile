all:
	gcc src/main.c -o manager -lpthread
	gcc src/partition.c -o partition

run:
	./manager

clean:
	rm -f manager partition

test:
	@echo "No automated tests defined"
