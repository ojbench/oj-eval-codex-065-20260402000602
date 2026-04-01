#pragma once
#include <vector>
#include <unordered_map>
#include <list>
#include <cstddef>

// Provided by judge
int* getNewBlock(int n);
void freeBlock(const int* block, int n);

class Allocator {
public:
    Allocator() {}
    ~Allocator() {
        for (const auto& ch : chunks_) {
            if (ch.base) freeBlock(ch.base, ch.blocks);
        }
    }

    int* allocate(int n) {
        if (n <= 0) return nullptr;
        const int ints_per_block = 4096 / (int)sizeof(int);

        // 1) Try current (last acquired) chunk tail first
        if (!chunks_.empty()) {
            Chunk& cur = chunks_.back();
            if (cur.base && cur.capacity - cur.offset >= n) {
                int* p = cur.base + cur.offset;
                record(p, n, &cur);
                cur.offset += n;
                cur.live += 1;
                cur.stack.push_back(Seg{p, n, false});
                return p;
            }
        }

        // 2) Reuse a completely free chunk that fits
        for (int i = (int)free_list_.size() - 1; i >= 0; --i) {
            Chunk* c = free_list_[i];
            if (!c) { free_list_.erase(free_list_.begin() + i); continue; }
            if (c->base && c->live == 0 && c->offset == 0 && c->capacity >= n) {
                // allocate from this chunk directly
                int* p = c->base + c->offset;
                record(p, n, c);
                c->offset += n;
                c->live += 1;
                c->stack.push_back(Seg{p, n, false});
                // remove from free list since no longer empty
                free_list_.erase(free_list_.begin() + i);
                return p;
            }
        }

        // 3) Need new chunk sized in 4096-byte blocks
        int blocks = (n + ints_per_block - 1) / ints_per_block;
        if (blocks <= 0) blocks = 1;
        int* base = getNewBlock(blocks);
        if (!base) return nullptr;

        Chunk c;
        c.base = base;
        c.blocks = blocks;
        c.capacity = blocks * ints_per_block;
        c.offset = 0;
        c.live = 0;
        chunks_.push_back(c);
        
        Chunk& cur = chunks_.back();
        int* p = cur.base + cur.offset;
        record(p, n, &cur);
        cur.offset += n;
        cur.live += 1;
        cur.stack.push_back(Seg{p, n, false});
        return p;
    }

    void deallocate(int* pointer, int n) {
        if (!pointer || n <= 0) return;
        auto it = allocs_.find(pointer);
        if (it == allocs_.end()) return; // undefined behavior per spec
        Alloc rec = it->second;
        allocs_.erase(it);
        Chunk* ch = rec.chunk;
        if (!ch) return;
        for (auto& seg : ch->stack) {
            if (seg.ptr == pointer && seg.size == n && !seg.freed) { seg.freed = true; break; }
        }
        if (ch->live > 0) ch->live -= 1;
        // rollback tail if possible
        while (!ch->stack.empty() && ch->stack.back().freed) {
            ch->offset -= ch->stack.back().size;
            ch->stack.pop_back();
        }
        // if chunk completely empty, make it reusable
        if (ch->live == 0) {
            ch->offset = 0;
            ch->stack.clear();
            // add to free list if not current chunk
            if (!chunks_.empty() && ch != &chunks_.back()) {
                bool present = false;
                for (auto* x : free_list_) if (x == ch) { present = true; break; }
                if (!present) free_list_.push_back(ch);
            }
        }
    }

private:
    struct Seg { int* ptr; int size; bool freed; };
    struct Chunk {
        int* base = nullptr;
        int blocks = 0;
        int capacity = 0; // in ints
        int offset = 0;   // in ints
        int live = 0;     // number of active segments
        std::vector<Seg> stack; // LIFO allocations within this chunk
    };
    struct Alloc { Chunk* chunk; int size; };

    void record(int* p, int n, Chunk* ch) { allocs_[p] = Alloc{ch, n}; }

    std::list<Chunk> chunks_;
    std::unordered_map<int*, Alloc> allocs_;
    std::vector<Chunk*> free_list_;
};
