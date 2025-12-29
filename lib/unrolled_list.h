#pragma once
#include <memory>
#include <stdexcept>
#include <vector>

template<typename T, size_t NodeMaxSize = 10, typename Allocator = std::allocator<T>>
class unrolled_list {
private:
    struct Node {
        T* elements;
        size_t size;
        Node* next;
        Node* prev;
        typename std::allocator_traits<Allocator>::template rebind_alloc<T> valueAlloc;  

        Node(const typename std::allocator_traits<Allocator>::template rebind_alloc<T>& alloc = typename std::allocator_traits<Allocator>::template rebind_alloc<T>())
            : elements(static_cast<T*>(::operator new(sizeof(T) * NodeMaxSize))), size(0), next(nullptr), prev(nullptr), valueAlloc(alloc) {}

        Node(const T& value, const typename std::allocator_traits<Allocator>::template rebind_alloc<T>& alloc = typename std::allocator_traits<Allocator>::template rebind_alloc<T>())
            : elements(static_cast<T*>(::operator new(sizeof(T) * NodeMaxSize))), size(1), next(nullptr), prev(nullptr), valueAlloc(alloc) {
            new (elements) T(value);
        }

        ~Node() {
            for (size_t i = 0; i < size; ++i) {
                std::allocator_traits<decltype(valueAlloc)>::destroy(valueAlloc, elements + i);
            }
            ::operator delete(elements);
        }
    };

    using NodeAlloc = typename std::allocator_traits<Allocator>::template rebind_alloc<Node>;
    using ValueAlloc = typename std::allocator_traits<Allocator>::template rebind_alloc<T>;
    NodeAlloc nodeAlloc;
    ValueAlloc valueAlloc;
    Node* head;
    Node* tail;
    size_t totalSize;

    public:
        class iterator;
        class const_iterator;
        class reverse_iterator;
        class const_reverse_iterator;

        using const_iterator = unrolled_list::const_iterator;
        using value_type = T; 
        using allocator_type = Allocator;
        using pointer = T*;     
        using const_pointer = const T*;
        using reference = T&;
        using const_reference = const T&;
        using size_type = size_t;
        using difference_type = std::ptrdiff_t;


    unrolled_list(const Allocator& alloc = Allocator())
        : nodeAlloc(alloc), valueAlloc(alloc), head(nullptr), tail(nullptr), totalSize(0) {}

    template<typename InputIterator>
    unrolled_list(InputIterator begin, InputIterator end, const Allocator& alloc = Allocator())
        : nodeAlloc(alloc), valueAlloc(alloc), head(nullptr), tail(nullptr), totalSize(0) {
        try {
            for (auto it = begin; it != end; ++it) {
                push_back(*it);
            }
        } catch (...) {
            clear();  
            throw;  
        }
    }

    unrolled_list(size_t n, const T& value, const Allocator& alloc = Allocator()) 
        : nodeAlloc(alloc), valueAlloc(alloc), head(nullptr), tail(nullptr), totalSize(0) {
        for (size_t i = 0; i < n; ++i) {
            push_back(value);
        }
    }
    
    unrolled_list(std::initializer_list<T> init) : nodeAlloc(), valueAlloc(), head(nullptr), tail(nullptr), totalSize(0) {
        for (const auto& val : init) {
            push_back(val);
        }
    }

    unrolled_list(unrolled_list&& other) noexcept
        : nodeAlloc(std::move(other.nodeAlloc)),
        valueAlloc(std::move(other.valueAlloc)),
        head(other.head), tail(other.tail), totalSize(other.totalSize) {
        other.head = other.tail = nullptr;
        other.totalSize = 0;
    }

    unrolled_list(const unrolled_list& other)
        : nodeAlloc(other.nodeAlloc), valueAlloc(other.valueAlloc), head(nullptr), tail(nullptr), totalSize(0) {
        for (auto& elem : other) {
            push_back(elem);
        }
    }

    unrolled_list(unrolled_list&& other, const Allocator& alloc) 
        : nodeAlloc(alloc), valueAlloc(alloc), totalSize(other.totalSize), head(other.head), tail(other.tail) {
        other.head = nullptr;
        other.tail = nullptr;
        other.totalSize = 0;
    }

    ~unrolled_list() {
        clear();
    }

    unrolled_list& operator=(const unrolled_list& other) {
        if (this != &other) { 
            clear();
            for (const auto& element : other) {
                push_back(element);
            }
        }
        return *this;
    }


    friend void swap(unrolled_list& lhs, unrolled_list& rhs) {
        using std::swap;
        swap(lhs.head, rhs.head);
        swap(lhs.tail, rhs.tail);
        swap(lhs.totalSize, rhs.totalSize);
        swap(lhs.valueAlloc, rhs.valueAlloc);
        swap(lhs.nodeAlloc, rhs.nodeAlloc);
    }

    void push_front(const T& value) {
        Node* newNode = nullptr;
        bool nodeAllocated = false;
        
        try {
            if (!head || head->size == NodeMaxSize) {
                newNode = std::allocator_traits<NodeAlloc>::allocate(nodeAlloc, 1);
                nodeAllocated = true;
                std::allocator_traits<NodeAlloc>::construct(nodeAlloc, newNode, value);
                newNode->next = head;
                if (head) {
                    head->prev = newNode;
                }
                head = newNode;

                if (!tail) {
                    tail = head; 
                }
            } else {
                for (size_t i = head->size; i > 0; --i) {
                    head->elements[i] = std::move(head->elements[i - 1]);
                }
                new (head->elements) T(value);
                ++head->size;
            }
            ++totalSize;

        } catch (...) {
            if (nodeAllocated) {
                std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, newNode); 
                std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, newNode, 1); 
            }
            throw;  
        }
    }


    void push_back(const T& value) {
    if (!tail || tail->size == NodeMaxSize) {
        Node* newNode = std::allocator_traits<NodeAlloc>::allocate(nodeAlloc, 1);
        bool nodeConstructed = false;

        try {
            std::allocator_traits<NodeAlloc>::construct(nodeAlloc, newNode, value, valueAlloc);
            nodeConstructed = true;

            if (tail) {
                tail->next = newNode;
                newNode->prev = tail;
            }
            tail = newNode;

            if (!head) {
                head = tail;
            }
                ++totalSize;
            } catch (...) {
                if (nodeConstructed) {
                    std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, newNode);
                }
                std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, newNode, 1);
                throw; 
            }
        } else {
            bool elementConstructed = false;

            try {
                new (tail->elements + tail->size) T(value);
                elementConstructed = true;
                ++tail->size;
                ++totalSize;
            } catch (...) {
                if (elementConstructed) {
                    tail->elements[tail->size].~T(); 
                }
                throw;
            }
        }
    }

    void clear() noexcept {
        Node* current = head;
        while (current) {
            Node* nextNode = current->next;
            std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, current);
            std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, current, 1);
            current = nextNode;
        }
        head = tail = nullptr;
        totalSize = 0;
    }

    T& front() {
        if (head) {
            return head->elements[0]; 
        }
        throw std::out_of_range("unrolled_list is empty");  
    }

    const T& front() const {
        if (head) {
            return head->elements[0];  
        }
        throw std::out_of_range("unrolled_list is empty"); 
    }


void pop_front() noexcept {
    if (head == nullptr || totalSize == 0) {
        return;  
    }

    std::allocator_traits<Allocator>::destroy(valueAlloc, head->elements);

    --head->size;
    --totalSize;

    if (head->size == 0) {
        Node* old_head = head;
        head = head->next;
        if (head) {
            head->prev = nullptr; 
        } else {
            tail = nullptr; 
        }

        std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, old_head);  
        std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, old_head, 1);
    }
}


    void pop_back() noexcept {
        if (tail == nullptr || totalSize == 0) {  
            return;
        }

        std::allocator_traits<Allocator>::destroy(valueAlloc, tail->elements + (tail->size - 1));

        --tail->size;
        --totalSize;
        if (tail->size == 0) {
            Node* old_tail = tail;
            tail = tail->prev;
            if (tail) {
                tail->next = nullptr;
            } else {
                head = nullptr; 
            }

            std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, old_tail);
            std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, old_tail, 1);
        }
    
    }


    bool operator==(const unrolled_list<T>& other) const {
        if (this->size() != other.size()) return false;
        auto it1 = this->begin();
        auto it2 = other.begin();
        while (it1 != this->end()) {
            if (*it1 != *it2) return false;
            ++it1;
            ++it2;
        }
        return true;
    }

iterator insert(const_iterator pos, size_type n, const T& value) {
    if (pos.node == nullptr) {
        throw std::out_of_range("Iterator is out of range.");
    }

    Node* currentNode = pos.node;
    size_t index = pos.index;

    Node* originalHead = head;
    Node* originalTail = tail;
    size_t originalSize = totalSize;

    for (size_t i = 0; i < n; ++i) {
        if (currentNode->size < NodeMaxSize) {
            try {
                for (size_t j = currentNode->size; j > index; --j) {
                    std::allocator_traits<Allocator>::construct(valueAlloc, currentNode->elements + j, currentNode->elements[j - 1]);
                    std::allocator_traits<Allocator>::destroy(valueAlloc, currentNode->elements + j - 1);
                }

                std::allocator_traits<Allocator>::construct(valueAlloc, currentNode->elements + index, value);
                ++currentNode->size;
            } catch (...) {
                head = originalHead;
                tail = originalTail;
                totalSize = originalSize;
                throw;
            }
        } else {
            Node* newNode = nullptr;
            try {
                newNode = std::allocator_traits<NodeAlloc>::allocate(nodeAlloc, 1);
                std::allocator_traits<NodeAlloc>::construct(nodeAlloc, newNode, value, valueAlloc);

                for (size_t i = NodeMaxSize - 1; i > index; --i) {
                    std::allocator_traits<Allocator>::construct(valueAlloc, newNode->elements + i, currentNode->elements[i - 1]);
                    std::allocator_traits<Allocator>::destroy(valueAlloc, currentNode->elements + i - 1);
                }

                std::allocator_traits<Allocator>::construct(valueAlloc, currentNode->elements + index, value);
                ++currentNode->size;

                if (currentNode->next) {
                    currentNode->next->prev = newNode;
                    newNode->next = currentNode->next;
                }
                currentNode->next = newNode;
                newNode->prev = currentNode;

                if (currentNode == tail) {
                    tail = newNode;
                }

                currentNode = newNode;
                index = 0;
            } catch (...) {
                if (newNode) {
                    std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, newNode);
                    std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, newNode, 1);
                }

                head = originalHead;
                tail = originalTail;
                totalSize = originalSize;
                throw;
            }
        }

        ++totalSize;
    }

    return iterator(currentNode, index);
}
iterator insert(const_iterator pos, const T& value) {
    if (pos.node == nullptr) {
        throw std::out_of_range("Iterator is out of range.");
    }

    Node* currentNode = pos.node;
    size_t index = pos.index;
    Node* originalHead = head;
    Node* originalTail = tail;
    size_t originalSize = totalSize;

    if (currentNode->size < NodeMaxSize) {
        try {
            for (size_t j = currentNode->size; j > index; --j) {
                std::allocator_traits<Allocator>::construct(valueAlloc, currentNode->elements + j, currentNode->elements[j - 1]);
                std::allocator_traits<Allocator>::destroy(valueAlloc, currentNode->elements + j - 1);
            }
            std::allocator_traits<Allocator>::construct(valueAlloc, currentNode->elements + index, value);
            ++currentNode->size;
        } catch (...) {
            head = originalHead;
            tail = originalTail;
            totalSize = originalSize;
            throw;
        }
    } else {
        Node* newNode = nullptr;
        try {
            newNode = std::allocator_traits<NodeAlloc>::allocate(nodeAlloc, 1);
            std::allocator_traits<NodeAlloc>::construct(nodeAlloc, newNode, value, valueAlloc);

            size_t elementsToMove = NodeMaxSize - index;
            for (size_t i = 0; i < elementsToMove; ++i) {
                std::allocator_traits<Allocator>::construct(valueAlloc, newNode->elements + i, currentNode->elements[index + i]);
                std::allocator_traits<Allocator>::destroy(valueAlloc, currentNode->elements + index + i);
            }

            currentNode->size = index;
            newNode->size = elementsToMove;

            if (currentNode->next) {
                currentNode->next->prev = newNode;
                newNode->next = currentNode->next;
            }
            currentNode->next = newNode;
            newNode->prev = currentNode;

            if (currentNode == tail) {
                tail = newNode;
            }

            std::allocator_traits<Allocator>::construct(valueAlloc, currentNode->elements + index, value);
            ++currentNode->size;
        } catch (...) {
            if (newNode) {
                std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, newNode);
                std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, newNode, 1);
            }
            head = originalHead;
            tail = originalTail;
            totalSize = originalSize;
            throw;
        }
    }

    ++totalSize;
    return iterator(currentNode, index);
}
iterator erase(const_iterator pos) noexcept {
    if (pos.node == nullptr) {
        return end();
    }

    Node* currentNode = pos.node;
    size_t index = pos.index;

    for (size_t i = index; i < currentNode->size - 1; ++i) {
        currentNode->elements[i] = std::move(currentNode->elements[i + 1]);
    }

    std::allocator_traits<Allocator>::destroy(valueAlloc, currentNode->elements + (currentNode->size - 1));
    --currentNode->size;
    --totalSize;

    if (currentNode->size == 0) {
        if (currentNode->prev) {
            currentNode->prev->next = currentNode->next;
        }
        if (currentNode->next) {
            currentNode->next->prev = currentNode->prev;
        }
        if (head == currentNode) {
            head = currentNode->next;
        }
        if (tail == currentNode) {
            tail = currentNode->prev;
        }

        std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, currentNode);
        std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, currentNode, 1);
    }

    return iterator(currentNode, index);
}
iterator erase(const_iterator first, const_iterator last) noexcept {
    if (first.node == nullptr || last.node == nullptr) {
        return end();
    }

    Node* currentNode = first.node;
    size_t firstIndex = first.index;
    size_t lastIndex = last.index;

    while (currentNode != last.node || firstIndex < lastIndex) {
        for (size_t i = firstIndex; i < currentNode->size - 1; ++i) {
            currentNode->elements[i] = std::move(currentNode->elements[i + 1]);
        }

        std::allocator_traits<Allocator>::destroy(valueAlloc, currentNode->elements + (currentNode->size - 1));
        --currentNode->size;
        --totalSize;

        if (currentNode->size == 0) {
            Node* nextNode = currentNode->next;
            if (currentNode->prev) {
                currentNode->prev->next = currentNode->next;
            }
            if (currentNode->next) {
                currentNode->next->prev = currentNode->prev;
            }
            if (head == currentNode) {
                head = currentNode->next;
            }
            if (tail == currentNode) {
                tail = currentNode->prev;
            }

            std::allocator_traits<NodeAlloc>::destroy(nodeAlloc, currentNode);
            std::allocator_traits<NodeAlloc>::deallocate(nodeAlloc, currentNode, 1);

            currentNode = nextNode;
            firstIndex = 0;
        } else {
            ++firstIndex;
        }
    }

    return iterator(last.node, last.index);
}
    size_t size() const { return totalSize; }

    allocator_type get_allocator() const {
        return valueAlloc; 
    }

    class iterator {
    public:
        Node* node;
        size_t index;
        using iterator_category = std::bidirectional_iterator_tag;
        using difference_type = std::ptrdiff_t;
        using value_type = T;
        using pointer = T*;
        using reference = T&;

        iterator(Node* n, size_t i) : node(n), index(i) {}

        reference operator*() {
            if (node == nullptr || index >= node->size) {
                throw std::out_of_range("Iterator is out of range.");
            }
            return node->elements[index];
        }

        pointer operator->() {
            if (node == nullptr || index >= node->size) {
                throw std::out_of_range("Iterator is out of range.");
            }
            return node->elements + index;
        }

        iterator& operator++() {
            if (node == nullptr) {
                throw std::out_of_range("Iterator is out of range.");
            }
            if (++index >= node->size) {
                node = node->next;
                index = 0;
            }
            return *this;
        }

        iterator operator++(int) {
            iterator temp = *this;
            ++(*this);
            return temp;
        }

        iterator& operator--() {
            if (node == nullptr) {
                throw std::out_of_range("Iterator is out of range.");
            }
            if (index == 0) {
                node = node->prev;
                index = node ? node->size - 1 : 0;
            } else {
                --index;
            }
            return *this;
        }

        bool operator==(const iterator& other) const {
            return node == other.node && index == other.index;
        }

        bool operator!=(const iterator& other) const {
            return !(*this == other);
        }
    };

    class const_iterator {
    public:
        Node* node;
        size_t index;
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        const_iterator(Node* n, size_t i) : node(n), index(i) {}
        const_iterator() : node(nullptr), index(0) {}
        const_iterator(const iterator& other) : node(other.node), index(other.index) {
            if (node == nullptr) {
                throw std::invalid_argument("Iterator is invalid.");
            }
        }

        reference operator*() const {
            if (node == nullptr || index >= node->size) {
                throw std::out_of_range("Iterator is out of range.");
            }
            return node->elements[index];
        }

        pointer operator->() const {
            if (node == nullptr || index >= node->size) {
                throw std::out_of_range("Iterator is out of range.");
            }
            return node->elements + index;
        }

        const_iterator& operator++() {
            if (node == nullptr) {
                throw std::out_of_range("Iterator is out of range.");
            }
            if (++index >= node->size) {
                node = node->next;
                index = 0;
            }
            return *this;
        }

        const_iterator& operator--() {
            if (node == nullptr) {
                throw std::out_of_range("Iterator is out of range.");
            }
            if (index == 0) {
                node = node->prev;
                if (node == nullptr) {
                    throw std::out_of_range("Iterator is out of range.");
                }
                index = node->size - 1;
            } else {
                --index;
            }
            return *this;
        }
        const_iterator operator++(int) {
            const_iterator temp = *this;
            ++(*this);
            return temp;
        }

        const_iterator operator--(int) {
            const_iterator temp = *this;
            --(*this);
            return temp;
        }

        bool operator==(const const_iterator& other) const {
            return node == other.node && index == other.index;
        }

        bool operator!=(const const_iterator& other) const {
            return !(*this == other);
        }
    };

    class reverse_iterator {
    public:
        Node* node;
        size_t index;
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        reverse_iterator(Node* n, size_t i) : node(n), index(i) {}
        reverse_iterator() : node(nullptr), index(0) {}
        reference operator*() {
            if (node == nullptr || index >= node->size) {
                throw std::out_of_range("Iterator is out of range.");
            }
            return node->elements[index];
        }

        pointer operator->() {
            if (node == nullptr || index >= node->size) {
                throw std::out_of_range("Iterator is out of range.");
            }
            return node->elements + index;
        }

        reverse_iterator& operator++() {
            if (node == nullptr) {
                throw std::out_of_range("Iterator is out of range.");
            }
            if (index == 0) {
                node = node->prev;
                index = node ? node->size - 1 : 0;
            } else {
                --index;
            }
            return *this;
        }
        reverse_iterator operator++(int) {
            reverse_iterator temp = *this;
            ++(*this);
            return temp;
        }

        reverse_iterator operator--(int) {
            reverse_iterator temp = *this;
            --(*this);
            return temp;
        }

        reverse_iterator& operator--() {
            if (node == nullptr) {
                throw std::out_of_range("Iterator is out of range.");
            }
            if (++index >= node->size) {
                node = node->next;
                index = 0;
            }
            return *this;
        }

        bool operator==(const reverse_iterator& other) const {
            return node == other.node && index == other.index;
        }

        bool operator!=(const reverse_iterator& other) const {
            return !(*this == other);
        }
    };
    class const_reverse_iterator {
    public:
        Node* node;
        size_t index;

        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        const_reverse_iterator(Node* n, size_t i) : node(n), index(i) {}
        const_reverse_iterator() : node(nullptr), index(0) {}
        const_reverse_iterator(const const_iterator& other) : node(other.node), index(other.index) {
            if (node == nullptr) {
                throw std::invalid_argument("Iterator is invalid.");
            }
        }

        reference operator*() const {
            if (node == nullptr || index >= node->size) {
                throw std::out_of_range("Iterator is out of range.");
            }
            return node->elements[index];
        }

        pointer operator->() const {
            if (node == nullptr || index >= node->size) {
                throw std::out_of_range("Iterator is out of range.");
            }
            return node->elements + index;
        }

        const_reverse_iterator& operator++() {
            if (node == nullptr) {
                throw std::out_of_range("Iterator is out of range.");
            }
            if (index == 0) {
                node = node->prev;
                if (node == nullptr) {
                    throw std::out_of_range("Iterator is out of range.");
                }
                index = node->size - 1;
            } else {
                --index;
            }
            return *this;
        }
        const_reverse_iterator operator++(int) {
            const_reverse_iterator temp = *this;
            ++(*this);
            return temp;
        }

        const_reverse_iterator& operator--() {
            if (node == nullptr) {
                throw std::out_of_range("Iterator is out of range.");
            }
            if (++index >= node->size) {
                node = node->next;
                if (node == nullptr) {
                    throw std::out_of_range("Iterator is out of range.");
                }
                index = 0;
            }
            return *this;
        }
        const_reverse_iterator operator--(int) {
            const_reverse_iterator temp = *this;
            --(*this);
            return temp;
        }

        bool operator==(const const_reverse_iterator& other) const {
            return node == other.node && index == other.index;
        }

        bool operator!=(const const_reverse_iterator& other) const {
            return !(*this == other);
        }
    };

    iterator begin() { return iterator(head, 0); }
    iterator end() { return iterator(nullptr, 0); }

    const_iterator begin() const { return const_iterator(head, 0); }
    const_iterator end() const { return const_iterator(nullptr, 0); }
    const_iterator cbegin() const { return const_iterator(head, 0); }
    const_iterator cend() const { return const_iterator(nullptr, 0); }

    reverse_iterator rbegin() { return reverse_iterator(tail, tail->size - 1); }
    reverse_iterator rend() { return reverse_iterator(nullptr, 0); }

    const_reverse_iterator rbegin() const { return const_reverse_iterator(tail, tail->size - 1); }
    const_reverse_iterator rend() const { return const_reverse_iterator(nullptr, 0); }

    size_type max_size() const {
        return std::numeric_limits<size_type>::max(); 
    }

    reference back() {
        if (tail == nullptr || totalSize == 0) { 
            throw std::out_of_range("unrolled_list is empty");
        }
        return tail->elements[tail->size - 1]; 
    }

    const_reference back() const {
        if (tail == nullptr || totalSize == 0) {
            throw std::out_of_range("unrolled_list is empty");
        }
        return tail->elements[tail->size - 1]; 
    }

    const_reverse_iterator crbegin() const {
        return const_reverse_iterator(tail, tail->size - 1);
    }

    const_reverse_iterator crend() const {
        return const_reverse_iterator(nullptr, 0);
    }

    bool empty() const {
        return totalSize == 0;
    }
};
