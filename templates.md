And yes, there are two shorter forms. Both rely on the same rule: when a concept introduces a type, the compiler fills in the concept's first argument, and you write only the rest. Here they are with a different concept, where all three
mean the same thing:

// what you have now: requires clause
template <typename T>
requires std::convertible_to<T, int>
void print(T value);

// 1. the concept replaces `typename`
template <std::convertible_to<int> T>
void print(T value);

// 2. constrained auto: no template line at all
void print(std::convertible_to<int> auto value);

The third is called an abbreviated function template (C++20). It's still a template: each auto parameter quietly becomes its own template parameter.

When to use which:

- Constrained auto: when you never need the type's name. That's the most compact.
- Concept in place of typename: when you need the name in the body, or two parameters must have the same type.
- requires clause: when the condition involves several types or combines concepts with && or ||.
