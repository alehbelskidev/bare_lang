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
// all fields pub, immutable by default
pub Theme : struct(pub in
    Color neutral
    Color primary
    Color secondary
    Color tertiary
)

// all fields pub, one exception
pub EditorConfig : struct(pub in
    priv [512]str font_path   // private override
    Option(Font)  font
    int           font_size
    float         roundness
    Theme         theme
)
```

`priv` only appears as an exception. The common case is silent.

For mutable fields, add `mut` to the struct modifier:

```bare
Context : struct(pub, mut in
    BlockLayout root
    Vector2     mouse_pos
    Vector2     mouse_delta
)
```

---

## Variables

```bare
x : 42          // immutable, type inferred — const int x = 42;
mut int count   // mutable, no value — int count = 0; (default by type)
```

Immutable bindings require a value at declaration. Mutable bindings without a value
are zero-initialized. `int x` without `mut` is a compile error — immutable with no value
makes no sense.

Reassignment uses bare space (no `:`) — only works on `mut` bindings:

```bare
count 99        // count = 99;
```

---

## Methods

Functions attached to a type. `(self)` marks them as instance methods:

```bare
pub Context (self) : free        : () : free self
pub Context (self) : print_mouse : () : printf("%", self)
```

Call syntax uses `.` for everything — the compiler emits `.` or `->` based on the type:

```bare
// value type — compiles to ctx.method()
ctx : Context(...)
ctx.method()

// pointer type (malloc) — compiles to ctx->method()
ctx : malloc Context(...)
ctx.method()
```

No manual distinction between `.` and `->`. The type carries that information already.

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

## Struct Initialization

Named fields use `.field` syntax consistently:

```bare
ctx : malloc Context(
    .padding : Vector2(.x 16, .y 16),
    .offset  : Vector2(.x 0,  .y 0),
)
```

`.field value` inside a constructor is positional named init — compiles to C designated initializers.

---

## Option and Result

Built into the compiler. Not a library, not a macro.

```bare
Option(Font)               // Some(value) | None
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
font : self.font?   // early return if None
font : self.font!   // panic if None
```

If-let for optional side effects:

```bare
if Some(font) : self.font
    UnloadFont(font)
end
```

---

## No Generics

`Option(T)`, `Result(T, E)`, and `[]T` are the only parametric types. They're special-cased in the compiler.

Everything else uses concrete types. If you need two versions of something, write two versions. The type checker thanks you. Future readers thank you.

Interfaces are structural — any type that has the required methods satisfies the interface. No explicit `implements`.

---

## defer

```bare
mut file : fopen(path, "r")
defer fclose(file)
```

Runs at end of scope. Compiles to a label + goto in C, or a cleanup block. No runtime cost.

You control the lifetime — `defer` right after allocation means cleanup happens at end of current scope. Place it where you need it.

---

## malloc and free

`malloc` and `free` are language keywords, not library functions. They're visually distinct from regular calls on purpose — you're doing something meaningful to memory.

```bare
ec : malloc EditorConfig(...)   // allocates and initializes
defer ec.free()                 // or explicit: free ec
```

No magic. No hidden allocator. You see exactly what's happening.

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

pub EditorConfig : init : () ref EditorConfig
    ec : malloc EditorConfig(
        .theme : Theme(
            .neutral   : Color(.r 12,  .g 12,  .b 14,  .a 255),
            .primary   : Color(.r 228, .g 228, .b 231, .a 255),
            .secondary : Color(.r 39,  .g 39,  .b 42,  .a 255),
            .tertiary  : Color(.r 82,  .g 82,  .b 91,  .a 255),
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

Lexer is written in C. Tokenizes `.bare` files into a typed token stream — keywords, primitives, PascalCase types, snake_case identifiers, literals, and punctuation all classified correctly.

Next: parser → AST → codegen.

Target: write the full transpiler in C.
First milestone: compile the examples in this document correctly.
