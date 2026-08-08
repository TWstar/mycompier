# mycompiler

`mycompiler` is now a small, ordinary C mini compiler. It reads a single C-like
source file and emits x86-64 GNU assembler in Intel syntax.

Supported language subset:

- one `int` function with no parameters, such as `int main() { ... }`
- integer local variables: `int x;` and `int x = expression;`
- assignments, `return`, `if`/`else`, and `while`
- integer literals and identifiers
- operators: `+`, `-`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>`, `>=`
- line comments (`// ...`) and block comments (`/* ... */`)

Build on Linux/macOS with a C++17 compiler:

```sh
g++ -std=c++17 -Wall -Wextra -pedantic lex.cpp syntax.cpp semantic.cpp -o mycompiler
```

Compile a mini C program:

```sh
./mycompiler examples/factorial.c factorial.s
cc -no-pie factorial.s -o factorial
./factorial
echo $?
```
