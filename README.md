# DeLang

A lightweight language that transpiles directly to C++. DeLang is designed to and aims to remove the boilerplate of C++ while remaining its performance.


### Why should I choose DeLang?

Let's be real with ourselves — learning a new language when something is clearly better isn't always the best idea; however, we can agree that while C++ _is_ powerful, it's also verbose. DeLang simplifies the syntax to allow rapid prototyping, such as you could with Python, but keeps features such as structures, pass-by-referencing, and explicit types.


### Syntax Comparison
| DeLang | C++ |
|---|---|
|`i8`|`int8_t`|
|`u8`|`uint8_t`|
|`i16`|`int16_t`|
|`u16`|`uint16_t`|
|`i`/`i32`|`int32_t`|
|`u`/`u32`|`uint32_t`|
|`i64`|`int64_t`|
|`u64`|`uint64_t`|
|`l`|`long`|
|`ll`|`long long`|
|`f`|`float`|
|`d`|`double`|
|`ld`|`long double`|
|`b`|`bool`|
|`s`|`std::string`|
|`str`|`struct`|
|`eq`/`==`|`==`|
|`neq`/`!=`|`!=`|
|`lt`/`<`|`<`|
|`lte`/`<=`|`<=`|
|`gt`/`>`|`>`|
|`gte`/`>=`|`>=`|
|`and`/`&&`|`&&`|
|`or`/`\|\|`|`\|\|`|
|`flp`|`for`|
|`lp`|`while`|
|`fn`|`return_type name()`|
|`v`|`void`|
|`ret`|`return`|
|`chk`|`if`|
|`el`|`else`|
|`in`|`std::cin`|
|`out`|`std::cout`|


### Code Comparison
| DeLang | C++ |
|---|---|
|`in x;`|`std::cin >> x;`|
|`out "Hello, World!";`|`std::cout << "Hello, World!" << std::endl;`|
|`lp (...) {...}`|`while (...) {...}`|
|`fn v x() {...}`|`void x() {...}`|
|`fn ld y() {...}`|`long double y() {...}`|


### DeLang Examples
```
str Player {
    s name;
    i hp;
    b hasKey;
};

fn v showStats(Player& p) {
    out "--- ", p.name, " | HP: ", p.hp, " ---";
}

out "--- DeLang Demo ---";
out "What is your name, traveller?";

Player p;
in p.name;
p.hp = 100;
p.hasKey = false;

b playing = true;

lp (playing) {
    showStats(p);
    out "You are in a cold room. Doors: 1. North  2. Search Chest  3. Exit Game";
    
    i choice = 0;
    in choice;

    chk (choice eq 1) {
        chk (p.hasKey) {
            out "You use the key and escape! YOU WIN!";
            playing = false;
        } el {
            out "The door is locked. Maybe there is a key nearby?";
        }
    } 
    el {
        chk (choice eq 2) {
            chk (p.hasKey) {
                out "The chest is empty now.";
            } el {
                out "You found a Rusty Key!";
                p.hasKey = true;
            }
        } 
        el {
            chk (choice eq 3) {
                out "Goodbye, ", p.name, "!";
                playing = false;
            } el {
                out "Invalid choice!";
            }
        }
    }
}
```
