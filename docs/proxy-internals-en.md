# Microsoft Proxy Library Internals Deep Dive (English)

## Overview

The Microsoft Proxy library is a modern C++20 library that implements **runtime polymorphism without inheritance**. Through type erasure and compile-time metaprogramming, it provides capabilities similar to Rust's `dyn Trait` while maintaining C++'s zero-cost abstraction principles.

## I. Core Question: How to Replace Inheritance-Based Polymorphism?

### Limitations of Traditional Virtual Functions

```cpp
// Traditional approach: inheritance required
struct Animal { virtual void speak() = 0; };
struct Dog : Animal { void speak() override { std::cout << "Woof\n"; } };
struct Cat : Animal { void speak() override { std::cout << "Meow\n"; } };

Animal* animals[] = { new Dog(), new Cat() };
```

**Problems**:
- Intrusive: All types must inherit from a common base
- Fixed vtable: Contains all virtual functions, cannot be pruned
- Object slicing: Value semantics prone to errors
- Cannot work with third-party types

### Proxy Library Solution

```cpp
// Completely independent types, no inheritance needed
struct Dog { void speak() const { std::cout << "Woof\n"; } };
struct Cat { void speak() const { std::cout << "Meow\n"; } };

// Define "interface" (facade)
PRO_DEF_MEM_DISPATCH(SpeakDispatch, speak);
struct Speakable : pro::facade_builder
    ::add_convention<SpeakDispatch, void() const>
    ::build {};

// Usage
Dog dog;
Cat cat;
pro::proxy<Speakable> animals[] = { &dog, &cat };
for (auto& a : animals) a->speak();  // Polymorphic call, no inheritance!
```

## II. Type Erasure Mechanism

### 2.1 Fat Pointer Structure

Memory layout of `proxy<F>`:

```cpp
template <facade F>
class proxy {
    details::meta_ptr<meta> meta_;      // "vtable" pointer
    alignas(max_align) byte ptr_[max_size]; // Object storage buffer
};
```

This is very similar to Rust's `Box<dyn Trait>`:

| Rust | C++ Proxy | Description |
|------|-----------|-------------|
| `data: *mut ()` | `ptr_: byte[]` | Points to actual object |
| `vtable: *const TraitVTable` | `meta_: meta_ptr` | Points to vtable |

**Key Code Location**: `include/proxy/v4/proxy.h:1193-1194`

### 2.2 Object Storage Strategies

`proxy` can store objects in three forms internally:

#### Small Buffer Optimization (SBO)

```cpp
// Small objects stored inline
int value = 42;
pro::proxy<Facade> p = pro::make_proxy<Facade>(value);
// value is stored directly in ptr_ buffer
```

- `max_size` and `max_align` defined by facade (default: 2 pointers)
- Uses `inplace_ptr<T>` wrapper
- **Key Code**: `include/proxy/v4/proxy.h:868-890, 1761-1798`

#### Heap Allocation

```cpp
// Large objects allocated on heap
std::string large_string(1000, 'x');
pro::proxy<Facade> p = pro::make_proxy<Facade>(large_string);
// large_string on heap, ptr_ stores allocated_ptr
```

- Automatically falls back to `allocated_ptr` or `compact_ptr`
- **Key Code**: `include/proxy/v4/proxy.h:1832-1854`

#### Pointer Wrapper

```cpp
// Wrap pointer to existing object
MyObject obj;
pro::proxy<Facade> p = &obj;  // Non-owning
pro::proxy<Facade> p2 = std::make_unique<MyObject>();  // Unique ownership
```

### 2.3 Comparison with Rust

| Feature | Rust `dyn Trait` | C++ `proxy<F>` |
|---------|------------------|----------------|
| Inline small objects | ❌ (Always heap) | ✅ SBO optimization |
| Reference semantics | `&dyn Trait` | `proxy_view<F>` |
| Ownership semantics | `Box<dyn Trait>` | `proxy<F>` |
| vtable location | Always pointer | Can inline (meta_ptr optimization) |

## III. Compile-Time VTable Generation

### 3.1 Facade Builder Magic

```cpp
struct Drawable : pro::facade_builder
    ::add_convention<DrawDispatch, void(std::ostream&)>
    ::add_convention<AreaDispatch, double() noexcept>
    ::support_copy<pro::constraint_level::nontrivial>
    ::build {};
```

**Compile-Time Expansion Process**:

1. **Type List Construction** (`add_convention`)
   ```cpp
   // Pseudo-code
   using convention_types = std::tuple<
       conv_impl<DrawDispatch, void(std::ostream&)>,
       conv_impl<AreaDispatch, double() noexcept>
   >;
   ```

2. **Generate Meta Structure** (`conv_traits`)
   ```cpp
   struct meta {
       invocation_meta<DrawDispatch, ...> draw;
       invocation_meta<AreaDispatch, ...> area;
       invocation_meta<copy_dispatch, ...> copy;
       invocation_meta<destroy_dispatch, ...> destroy;
   };
   ```

3. **Specialize for Each Type** (for `Rectangle`)
   ```cpp
   template <>
   constexpr meta storage<Rectangle> = {
       .draw = { &invoke_dispatch<Rectangle, DrawDispatch, ...> },
       .area = { &invoke_dispatch<Rectangle, AreaDispatch, ...> },
       .copy = { &invoke_dispatch<Rectangle, copy_dispatch, ...> },
       .destroy = { &invoke_dispatch<Rectangle, destroy_dispatch, ...> }
   };
   ```

**Key Code Locations**:
- Facade builder: `include/proxy/v4/proxy.h:2004-2074`
- Conv traits: `include/proxy/v4/proxy.h:462-483`
- Meta composition: `include/proxy/v4/proxy.h:777-785`

### 3.2 Invocation Meta Structure

```cpp
template <class F, bool IsDirect, class D, class O>
struct invocation_meta {
    using dispatcher_type = R (*)(proxy<F>&, Args...) noexcept(NE);
    dispatcher_type dispatcher;
};
```

Each meta is a function pointer slot, similar to an entry in a traditional vtable.

**Key Code**: `include/proxy/v4/proxy.h:400-408`

### 3.3 Composite Meta (Inheritance Composition)

```cpp
// Multiple invocation_meta combined via inheritance
template <class... Ms>
struct composite_meta : Ms... {};

// Final vtable contains all conventions
using final_meta = composite_meta<
    lifetime_meta<copy_dispatch>,
    lifetime_meta<relocate_dispatch>,
    lifetime_meta<destroy_dispatch>,
    invocation_meta<DrawDispatch>,
    invocation_meta<AreaDispatch>
>;
```

**Key Code**: `include/proxy/v4/proxy.h:411-417`

## IV. Function Dispatch Mechanism

### 4.1 Call Chain

```cpp
pro::proxy<Drawable> p = pro::make_proxy<Drawable, Rectangle>(3, 5);
p->Draw(std::cout);
```

**Complete Dispatch Flow**:

```
1. p->Draw(out)
   ↓
2. proxy_invoke<DrawDispatch, void(std::ostream&)>(p, out)
   ↓
3. invoke_impl<DrawDispatch, ...>(p, out)
   ↓  Retrieve dispatcher from meta_
4. dispatcher(p, out)
   ↓  dispatcher = &invoke_dispatch<Rectangle, ...>
5. invoke_dispatch<Rectangle, DrawDispatch, ...>(p, out)
   ↓  Cast ptr_ to Rectangle*
6. DrawDispatch()(rectangle, out)
   ↓
7. rectangle.Draw(out)  // Final call
```

**Key Code Locations**:
- `proxy_invoke`: `include/proxy/v4/proxy.h:1197-1240`
- `invoke_impl`: `include/proxy/v4/proxy.h:892-918`
- `invoke_dispatch`: `include/proxy/v4/proxy.h:293-317`

### 4.2 Direct vs Indirect Conventions

```cpp
// Direct: Use proxy itself as operand
template <class P>
decltype(auto) get_operand(P&& ptr) {
    return std::forward<P>(ptr);  // Return proxy directly
}

// Indirect: Dereference to get object
template <class P>
decltype(auto) get_operand(P&& ptr) {
    return *std::forward<P>(ptr);  // Return object reference
}
```

This choice is made at **compile-time**, avoiding runtime branches.

**Key Code**: `include/proxy/v4/proxy.h:281-291`

### 4.3 Fat Pointer Overhead and Optimizations

**Proxy as a Fat Pointer**:
```cpp
struct proxy {
    meta_ptr meta_;  // vtable pointer: 8 bytes
    byte ptr_[N];    // data pointer or buffer: 8-16 bytes
};                   // Total: 16-24 bytes
```

Compared to traditional virtual function pointer `Base*` (8 bytes), proxy is **2-3x larger**.

#### Call Overhead Analysis

**Key Insight**: Fat pointer has **lower** call overhead because it doesn't need extra pointer dereferencing.

```cpp
// Traditional virtual function: Base* ptr (thin pointer)
ptr->func()
→ Dereference ptr to get object      (memory access 1)
→ Read object's vptr                 (memory access 2)
→ Read function pointer from vtable  (memory access 3)
→ Call function
// Total: 3 memory accesses

// Proxy: proxy<F> p (fat pointer, value type)
p->func()
→ Read p.meta_'s dispatcher      (memory access 1, meta inside p)
→ Call dispatcher(p.ptr_)        (memory access 2, access data)
// Total: 2 memory accesses
// Cache advantage: meta_ and ptr_ in same cache line
```

**Performance Advantages**:
1. **Fewer memory accesses**: 2 vs 3
2. **Better cache locality**: meta and data stored adjacently, more likely in same cache line
3. **Even better with meta inlining**: If meta inlined into proxy, dispatcher directly in struct, 0 pointer chases

**Tradeoff**:
- **Advantage**: Better call performance
- **Disadvantage**: Higher passing overhead (16 vs 8 bytes)

**Conclusion**: Proxy call performance **superior** to traditional virtual functions, but slower when passing pointers.

**Performance Testing**: Detailed benchmarks in [Official Blog](https://devblogs.microsoft.com/cppblog/analyzing-the-performance-of-the-proxy-library/)

#### Proxy Library Core Optimizations

##### 1. Meta Inlining (Reduce Memory Accesses)
Small vtables (<= 16 bytes) embedded directly in proxy, no extra pointer dereference on calls.

**Code**: `include/proxy/v4/proxy.h:825-866`

##### 2. Trivial Relocatability (Optimize Move)
Bitwise-copyable objects use `memcpy` directly, avoiding constructor/destructor calls.

**Code**: `include/proxy/v4/proxy.h:247-251, 1145-1149`

##### 3. Direct Convention (Compile-Time Path Selection)
Decides at compile-time whether to dereference `ptr_` based on convention type, avoiding runtime branches.

**Code**: `include/proxy/v4/proxy.h:281-291`

##### 4. Noexcept Propagation (Help Compiler)
Compiles `noexcept` into dispatcher type, compiler can generate better code.

**Code**: `include/proxy/v4/proxy.h:324-335`

## V. Compile-Time Constraint System


## V. Compile-Time Constraint System

### 5.1 Concept Hierarchy

```cpp
// 1. proxiable: Does pointer wrapper satisfy facade?
template <class P, class F>
concept proxiable = /* ... */;

// 2. proxiable_target: Can value type be observed as facade?
template <class T, class F>
concept proxiable_target = proxiable<observer_ptr<T&>, observer_facade<F>>;

// 3. inplace_proxiable_target: Can value type be inlined?
template <class T, class F>
concept inplace_proxiable_target = proxiable<inplace_ptr<T>, F>;
```

**Rust Analogy**:
```rust
// Rust trait bound
fn foo<T: Trait>(x: T) { }          // proxiable_target
fn bar(x: &dyn Trait) { }           // proxiable (proxy_view)
fn baz(x: Box<dyn Trait>) { }       // proxiable (proxy)
```

**Key Code**: `include/proxy/v4/proxy.h:1750-1804`

### 5.2 Constraint Checking Flow

```cpp
// Compile-time check chain
template <class P, class F>
consteval void diagnose_proxiable() {
    bool verdict = true;
    verdict &= diagnose_proxiable_size_too_large<P, F, sizeof(P), F::max_size>();
    verdict &= diagnose_proxiable_align_too_large<P, F, alignof(P), F::max_align>();
    verdict &= diagnose_proxiable_insufficient_copyability<P, F, F::copyability>();
    verdict &= diagnose_proxiable_insufficient_relocatability<P, F, F::relocatability>();
    verdict &= diagnose_proxiable_insufficient_destructibility<P, F, F::destructibility>();
    verdict &= diagnose_proxiable_conv<P>();  // Functions for each convention
    verdict &= diagnose_proxiable_refl<P>();  // Each reflection requirement
}
```

**Static Assertion Messages on Failure**:
- `"not proxiable due to size too large"`
- `"not proxiable due to insufficient copyability"`
- `"not proxiable due to a required convention not implemented"`

**Key Code**: `include/proxy/v4/proxy.h:793-809`

## VI. In-Depth Comparison with Rust Trait Objects

### 6.1 Design Philosophy

| Dimension | Rust `dyn Trait` | C++ `proxy<F>` |
|-----------|------------------|----------------|
| **Static checking** | Trait bound (`T: Trait`) | Concept (`proxiable<P, F>`) |
| **Dynamic dispatch** | vtable pointer | meta_ pointer |
| **Object storage** | Always heap (`Box`) | SBO optimization |
| **Lifetime** | Compiler tracking | Facade constraints |
| **Interface composition** | Trait + Supertrait | `add_facade` |

### 6.2 Fat Pointer Comparison

**Rust `Box<dyn Trait>`**:
```rust
// Memory layout (pseudo-code)
struct BoxDynTrait {
    data: *mut (),           // Heap object
    vtable: &'static VTable, // Static vtable
}
```

**C++ `proxy<F>`**:
```cpp
// Memory layout
struct proxy {
    meta_ptr meta_;     // vtable pointer or inlined vtable
    byte ptr_[N];       // SBO buffer or pointer wrapper
};
```

**Key Differences**:
- Rust: Data always on heap
- C++: Data can be on stack (SBO) or heap

### 6.3 Performance Characteristics Comparison

**Key Understanding**: Polymorphism needs pointers, but proxy is a fat pointer **value type**, not a pointer itself.

| Dimension | C++ `Base*` | Rust `Box<dyn>` | Proxy (SBO) | Proxy (Heap) |
|-----------|------------|----------------|-------------|--------------|
| **Type nature** | Thin pointer | Fat pointer (owning) | **Fat pointer (value)** | Fat pointer (owning) |
| **Size** | 8 bytes | 16 bytes | 16-24 bytes | 16 bytes |
| **Function call** | 3 memory accesses | 2 memory accesses | **2 accesses** (fewer with meta inlining) | 2 memory accesses |
| **Cache locality** | Poor (object/vtable separated) | Poor (data/vtable separated) | **Excellent** (meta+data adjacent) ✅ | Poor |
| **Passing overhead** | Copy 8 bytes | Copy 16 bytes | Copy 16-24 bytes | Copy 16 bytes |
| **Object storage** | Heap/Stack | Heap | **Stack inline** ✅ | Heap |
| **Object overhead** | +8 bytes (vptr) | 0 | 0 | 0 |
| **Polymorphic capability** | Requires inheritance | Requires impl Trait | **No type modification** ✅ | No type modification |

**Key Observations**:
1. **Call performance**: Proxy (2 accesses) **superior** to traditional virtual functions (3 accesses)
2. **Cache friendliness**: Proxy SBO mode has meta+data in same structure, higher cache hit rate
3. **Tradeoff**: Sacrifices passing efficiency (2x size) for faster calls + inheritance-free polymorphism
4. **Selection guide**:
   - Frequent passing + few calls → Traditional virtual functions (thin pointer)
   - Frequent calls + small objects → **Proxy SBO optimal** ✅
   - Need ownership tracking → Rust `Box<dyn Trait>`

**Actual Performance**: See [Official Benchmarks](https://devblogs.microsoft.com/cppblog/analyzing-the-performance-of-the-proxy-library/), Proxy matches or beats virtual functions in most scenarios.

### 6.4 Code Example Comparison

**Rust**:
```rust
trait Drawable {
    fn draw(&self);
}

struct Circle;
impl Drawable for Circle {
    fn draw(&self) { println!("Circle"); }
}

fn use_drawable(d: Box<dyn Drawable>) {
    d.draw();
}
```

**C++ Proxy**:
```cpp
PRO_DEF_MEM_DISPATCH(DrawDispatch, draw);
struct Drawable : pro::facade_builder
    ::add_convention<DrawDispatch, void() const>
    ::build {};

struct Circle {
    void draw() const { std::cout << "Circle\n"; }
};

void use_drawable(pro::proxy<Drawable> d) {
    d->draw();
}
```

## VII. Advanced Features

### 7.1 Proxy View (Borrowing Semantics)

```cpp
// Similar to Rust's &dyn Trait
void process(pro::proxy_view<Drawable> view) {
    view->draw();  // Read-only access, non-owning
}

Circle c;
process(&c);  // Auto converts to proxy_view
```

**Key Code**: `include/proxy/v4/proxy.h:2096-2110`

### 7.2 Reflection (RTTI)

```cpp
struct DrawableWithRTTI : pro::facade_builder
    ::add_convention<DrawDispatch, void()>
    ::add_skill<pro::skills::rtti>
    ::build {};

pro::proxy<DrawableWithRTTI> p = pro::make_proxy<DrawableWithRTTI, Circle>();

// Runtime type query
if (auto* circle = pro::proxy_cast<Circle>(p)) {
    // Cast succeeded
}
```

**Key Code**: `include/proxy/v4/proxy.h:1844-1903`

### 7.3 Weak Proxy (Weak References)

```cpp
struct WeakDrawable : pro::facade_builder
    ::add_convention<DrawDispatch, void()>
    ::add_skill<pro::skills::as_weak>
    ::build {};

pro::proxy<WeakDrawable> p = pro::make_proxy_shared<WeakDrawable, Circle>();
pro::weak_proxy<WeakDrawable> wp = pro::proxy_view<WeakDrawable>{p};

if (auto locked = wp.lock()) {
    locked->draw();  // Similar to std::weak_ptr::lock()
}
```

**Key Code**: `include/proxy/v4/proxy.h:2112-2126`

## VIII. Summary

### Core Innovations

1. **Type Erasure**: Implements inheritance-free polymorphism via `ptr_` buffer and `meta_` vtable
2. **Compile-Time Optimization**: Facade builder generates type-safe vtables at compile time
3. **Pointer Semantics**: Maintains "pointing to object" semantics, avoids object slicing
4. **Flexible Storage Strategy**: Three modes (SBO, heap, pointer wrapper) auto-selected
5. **Zero-Cost Abstraction**: Achieves virtual function level performance through trivial relocatability, noexcept, meta inlining optimizations

### Use Cases

**Recommended**:
- Need polymorphism without modifying existing types
- Need dynamic composition of multiple interfaces
- Need precise control over vtable contents
- Performance-sensitive with small objects (SBO advantage)

**Not Recommended**:
- Simple single-inheritance hierarchy (traditional virtual functions simpler)
- Heavy downcasting needs (RTTI overhead)
- Extreme performance requirements (static dispatch better)

### Comparison with Other Solutions

| Solution | Intrusiveness | Performance | Flexibility |
|----------|---------------|-------------|-------------|
| Traditional virtual | High | Good | Low |
| std::function | Low | Fair | Medium |
| std::any | Low | Poor | High |
| **proxy** | **Low** | **Good** | **High** |

---

**Reference Code Location**: `include/proxy/v4/proxy.h`

**Related Resources**:
- [Official Documentation](https://microsoft.github.io/proxy/)
- [Design Proposal P3086](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/p3086r4.pdf)
- [Performance Analysis Blog](https://devblogs.microsoft.com/cppblog/analyzing-the-performance-of-the-proxy-library/)
