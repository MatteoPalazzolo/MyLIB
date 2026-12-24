## Naming Files
All files should be named as follows: `MyMODULE`, `MyRIT`, `MySYNTH`, `MyTIMER`, `MyGRAPHICS`, `MyCOLLISIONS`.

Spacing words is not possible, you must choose a single word, preferebly short, filename that also describes well the module intentions.


## Naming Types
ALL public structs and enums must always be defined the `typedef` way.
Types should ALWAYS post-pend the `_t`.

Types are divided in two groups:
- **Global generic types**, such as `vec2_uint16_t` (such types must be defined in the root module of the library)
- **Module related types**, such as `MyTIMER_id_t` or `MyTIMER_interrupt_flag_t`


## Naming Enums Entries
All enum entries should be written in `UPPER_SNAKE_CASE`, and should always start with the `typedef` name (without the `_t`).

In order to convey clearly that it is a constant value the MySOMETHING prefix becomes MYSOMETHING (also true for module-related defines)

**Global generic enums** (following the generic type directives):
- Example for `bool_t`: `BOOL_FALSE`, `BOOL_TRUE`
- Example for `axis_t`: `AXIS_X`, `AXIS_Y`, `AXIS_Z`

**Module related enums** (following the generic type directives):
- Example for `MyTIMER_id_t`: `MYTIMER_ID_0`, `MYTIMER_ID_1`
- Example for `MyTIMER_interrupt_flag_t`: `MYTIMER_FLAG_OVERFLOW`, `MYTIMER_FLAG_MATCH`

> **Optional:** when an enum is used to size arrays or iterate, append a sentinel entry ending in `_COUNT` (e.g., `MyTIMER_ID_COUNT`).


## Naming Functions

### Public functions
All "public" functions should start with the file's name in UPPERCASE, followed by the function name in `lower_snake_case`.

Examples:
```c
void MySONG_init(void)
```

### Static functions
Static functions should be named in `lower_snake_case` without pre-pending the file's name.

Examples:
```c
static void play_current_note(void);
```

If you are considering to make a function "public" in the future, but you want it static for now, you can use the public naming convetion while keeping it static.

```c
static void MyRIT_set_counter(uint32_t val);
```