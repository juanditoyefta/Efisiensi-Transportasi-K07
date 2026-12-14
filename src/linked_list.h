#ifndef K07_LINKED_LIST_H
#define K07_LINKED_LIST_H

#include "candidate.h"

#include <iosfwd>
#include <string>

namespace k07 {

struct Node {
    Candidate data;
    Node* next = nullptr;
    explicit Node(const Candidate& value) : data(value), next(nullptr) {}
};

enum class UpdateResult {
    Updated,
    NotFound,
    DuplicateId
};

class LinkedList {
public:
    LinkedList() = default;
    ~LinkedList();

    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    LinkedList(LinkedList&& other) noexcept;
    LinkedList& operator=(LinkedList&& other) noexcept;

    Node* head() const { return head_; }
    Node* tail() const { return tail_; }
    int count() const { return count_; }
    bool empty() const { return head_ == nullptr; }

    Node* append(const Candidate& value);
    Node* prepend(const Candidate& value);
    Node* findById(const std::string& id) const;
    UpdateResult updateById(const std::string& id, const Candidate& value);
    bool removeById(const std::string& id);
    bool removeHead();
    bool removeTail();
    void clear();
    void print(std::ostream& out) const;
    void printPointers(std::ostream& out) const;

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    int count_ = 0;
};

}

#endif
