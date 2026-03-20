# xchip8

My implementation of the historical [Chip-8 intepreted programming language](https://en.wikipedia.org/wiki/CHIP-8) for fun and **not** profit.
![Screen.png](./screen.png)

## Usage

Simply run the program with the ROM to load:

```sh
./xchip8 <ROM>
```

Popular ROMs can be downloaded from [here](https://github.com/kripod/chip8-roms).

## Building

Build with:

```sh
# include debug symbols and prints instruction steps
make DEBUG=1|0
```

## Test
There is just one test for now, but you can run all available tests with:

```
make test
```

## References

The implementation followed this reference: http://devernay.free.fr/hacks/chip8/C8TECH10.HTM

## Development setup
Generate a `compile_commands.json` using [Bear]("https://github.com/rizsotto/Bear"):

```sh
bear -- make
```
