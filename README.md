# xchip8

My implementation of the historical Chip8 processor for fun and **not** profit.

## Usage

Simply run the program with the ROM to load:

```sh
./xchip8 <ROM>
```

## Building

Build with:

```sh
make DEBUG=1|0 # include debug symbols and prints instruction steps
```

## Test
There is just one test for now, but you can run all available tests with:

```sh
make test
```
