# Bare
### A syntactic layer over C. Nothing more. Nothing less.

---

## Why

I've been writing C for a few months. I like C. I like that I know exactly what's happening — where memory lives, what a function call costs, what a struct looks like on the wire.

But I got tired of certain things. Not the semantics — the noise.

- `typedef struct { ... } Name;` — why twice?
- `int* a, b;` — `b` is not a pointer, surprise
- `void (*fn)(int, float)` — pointer-to-function declarations are archaeology
- Header files as a manual contract between you and yourself

So I built Bare. It compiles to C. It *is* C, just written differently. If you know C, you already know what every Bare program does — you just don't have to type the ceremony.

This is a personal project. For fun. I'm not trying to replace anything.

---

## Core Idea: One Binding Operator

Everything in Bare is a binding. The `:` operator always means the same thing:

```
name : value
```

What the binding *creates* depends on what's on the right side. A struct, a function, a variable — the parser figures it out from context and casing.

```bare
// variable
count : 0

// function
add : (int a, int b) : a + b

// struct
Point : struct(
    int x
    int y
)
```

No separate `typedef`, `=`, `{}` for each case. One operator, one rule.

---

## Naming as Semantics

The parser uses casing as a signal — not just convention:

- `PascalCase` → type or struct
- `snake_case` → variable or function

This means the lexer knows what it's looking at before it parses it. No lookahead needed.

---

## Access Modifiers

Fields inside a struct inherit their access from the struct declaration:

```bare
// all fields pub by default
pub Theme : struct(pub in
    Color neutral
    Color primary
    Color secondary
    Color tertiary
)

// all fields pub, one exception
pub EditorConfig : struct(pub in
    priv [512]str font_path   // private override
    Font          font
    int           font_size
    float         roundness
    Theme         theme
)
```

`priv` only appears as an exception. The common case is silent.

---

## Methods

Functions attached to a type. `(self)` marks them as instance methods:

```bare
pub Context (self) : free          : () : free self
pub Context (self) : print_mouse   : () : printf("%", self)
```

Two call syntaxes, based on how the value was allocated:

```bare
// value type — dot call
ctx : Context(...)
ctx.method()

// pointer (malloc) — arrow call
ctx : malloc Context(...)
ctx > method()
```

The operator carries the semantic. `>` means "dereference and call". No hidden rules.

Static (no self) calls use the type as namespace:

```bare
ctx : Context::init()
```

---

## Arrays and Slices

```bare
[512]str    // static buffer — char[512] in C
[]str       // slice — { char* ptr, int len, int cap }
[24]int     // int[24]
[]int       // int slice
```

`[N]T` is a fixed array. `[]T` is a slice. Same syntax, presence of N tells you which.

---

## Option and Result

Built into the compiler. Not a library, not a macro.

```bare
Option(Font)          // Some(value) | None
Result(EditorConfig, str)  // Ok(value) | Err(msg)
```

Pattern matching:

```bare
match file
    Some : (ref File value) : read(value)
    None :                  : fatal("can't open")
end
```

Unwrap shorthand:

```bare
font : self > font?     // early return if None
font : self > font!     // panic if None
```

If-let for optional side effects:

```bare
if Some(font) : self > font
    UnloadFont(font)
end
```

---

## No Generics

`Option(T)`, `Result(T, E)`, and `[]T` are the only parametric types. They're special-cased in the compiler.

Everything else uses concrete types. If you need two versions of something, write two versions. The type checker thanks you. Future readers thank you.

---

## defer

```bare
mut file : fopen(path, "r")
defer fclose(file)
```

Runs at end of scope. Compiles to a label + goto in C, or a cleanup block. No runtime cost.

---

## A Real Example

Original C:

```c
typedef struct {
    Font font;
    char fontPath[512];
    int fontSize;
    float roundness;
    Theme theme;
} EditorConfig;

EditorConfig* EC_Init() {
    EditorConfig* ec = malloc(sizeof(EditorConfig));
    if (ec != NULL) {
        ec->theme = (Theme){
            .neutral   = {12, 12, 14, 255},
            .primary   = {228, 228, 231, 255},
            .secondary = {39, 39, 42, 255},
            .tertiary  = {82, 82, 91, 255},
        };
        ec->roundness = 0.0f;
        ec->fontSize  = 14;
    }
    return ec;
}
```

Same thing in Bare:

```bare
pub EditorConfig : struct(pub in
    priv [512]str font_path
    Option(Font)  font
    int           font_size
    float         roundness
    Theme         theme
)

pub EditorConfig : init : () : ref EditorConfig
    ec : malloc EditorConfig(
        .theme : Theme(
            .neutral   : Color(r 12,  g 12,  b 14,  a 255),
            .primary   : Color(r 228, g 228, b 231, a 255),
            .secondary : Color(r 39,  g 39,  b 42,  a 255),
            .tertiary  : Color(r 82,  g 82,  b 91,  a 255),
        ),
        .roundness : 0.0,
        .font_size : 14,
    )
    match ec
        Some : (ref EditorConfig value) : value
        None :                          : fatal("alloc failed")
    end
end
```

Same semantics. No hidden allocator, no GC, no runtime. Just less noise.

---

## What Bare Is Not

- Not a safe language. You can still shoot yourself in the foot.
- Not a replacement for C. It compiles *to* C.
- Not trying to be Rust. No borrow checker, no lifetimes.
- Not for everyone. If you're happy writing C headers, keep writing C headers.

---

## Status

Design phase. Transpiler not written yet. This document is the spec.

Target: write the transpiler in C.
First milestone: compile this document's examples correctly.
