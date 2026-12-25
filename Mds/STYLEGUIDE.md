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

## Opaque Pointers, Factories and Acquisitions

In un sistema complesso i moduli utilizzano facilmente formulazioni orientate agli oggetti.
In particolare si verificano quattro situazioni, ognuna delle quali necessita di venir identificata in modo quanto più trasparente possibile nel contratto dell'API, quando necessario.

- **Acquisizione di risorsa finita con puntatore opaco (tendenzialmente hardware):**<br>
Opzionalmente può prevedere un sistema di locking, o di reference counting, richiedendo quindi di fare un release alla fine del suo utilizzo.<br>
La coppia di funzioni getter e free va nominata preferibilmente come `acquire` (o `get`, accettabile ma non preferibile) e `release`.<br>
Indipendentemente dal contesto di riferimento è sempre preferibile implementare una release, anche nel caso in cui non ci sia nessuna operazione da svolgere a fine lifecycle, in vista di modifiche future, che altrimenti stravolgerebbero la code-base.<br>
Nel commento di spiegazione dell'API è necessario documentare e giustificare l'utilizzo o il mancato utilizzo di reference counting e di locking.

- **Creazione di risorsa software registrata internamente al modulo (allocata con buffer statico o con malloc, concettualmente indifferente):**<br>
Risorsa allocata internamente al modulo, attraverso un buffer statico preallocato con un MAX_COUNT o tramite l'utilizzo di malloc (sconsigliabile in questo contesto embedded).<br>
Per sua natura questo tipo di risorsa necessita di essere liberata qualora non venga più utilizzata.<br>
La nomenclatura di tale sistema dovrebbe riportare la coppia `create` (o  `new`, accettabile ma non preferibile) e `destroy`<br>
Nel commento di spiegazione dell'API è necessario documentare la strategia di allocazione, se avviene utilizzando malloc + free o con buffer statico pre-allocato (con macro pubblica che esponga il numero massimo di oggetti del buffer).

- **Creazione di risorsa software restituita per valore (factory pattern):**<br>
In questo caso non è necessario gestire alcun tipo di lifecycle del componente, poiché si tratta di un semplice costruttore / istanziatore di una struttura, che viene passata per valore.<br>
Necessita quindi esclusivamente del verbo `make` in fase di creazione.

- **Polimorfismo con risorse sia hardware che software:**<br>
Può succedere di volere un'interfaccia comune che, facendo uso di polimorfismo, magari con tagged union, ci si trovi a gestire più di un metodo che istanzi risorse sia hardware che software, come nel caso del target di MyGRAPHICS.<br>
In queste situazioni è preferibile utilizzare `release` come singola funzione di fine lifecycle che gestisca al suo interno ogni risorsa a suo modo, implicitamente.<br>
Nel commento dell'API è fondamentale esplicitare le strategie di gestione di ogni tipo di risorsa. Da compilare facendo riferimento alle esigenze di commento di ogni risorsa utilizzata.

> Nota bene: ogni API necessita di un commento nel file di header in cui vengono palesati i funzionamenti interni in linea con quanto esplicitato sotto ogni punto, dove presente.