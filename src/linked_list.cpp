#include "linked_list.h"

#include <cctype>
#include <cstddef>
#include <ostream>
#include <string>
#include <utility>

namespace k07 {
namespace {

bool idsEqual(const std::string& left, const std::string& right) {
    if (left.size() != right.size()) {
        return false;
    }
    for (std::size_t i = 0; i < left.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(left[i])) !=
            std::tolower(static_cast<unsigned char>(right[i]))) {
            return false;
        }
    }
    return true;
}

}

LinkedList::~LinkedList() {
    clear();
}

LinkedList::LinkedList(LinkedList&& other) noexcept
    : head_(other.head_), tail_(other.tail_), count_(other.count_) {
    other.head_ = nullptr;
    other.tail_ = nullptr;
    other.count_ = 0;
}

LinkedList& LinkedList::operator=(LinkedList&& other) noexcept {
    if (this != &other) {
        clear();
        head_ = other.head_;
        tail_ = other.tail_;
        count_ = other.count_;
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.count_ = 0;
    }
    return *this;
}

Node* LinkedList::append(const Candidate& value) {
    if (findById(value.idRute) != nullptr) {
        return nullptr;
    }
    Node* node = new Node(value);
    if (tail_ == nullptr) {
        head_ = node;
        tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    ++count_;
    return node;
}

Node* LinkedList::prepend(const Candidate& value) {
    if (findById(value.idRute) != nullptr) {
        return nullptr;
    }
    Node* node = new Node(value);
    node->next = head_;
    head_ = node;
    if (tail_ == nullptr) {
        tail_ = node;
    }
    ++count_;
    return node;
}

Node* LinkedList::findById(const std::string& id) const {
    Node* current = head_;
    while (current != nullptr) {
        if (idsEqual(current->data.idRute, id)) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

UpdateResult LinkedList::updateById(const std::string& id,
                                    const Candidate& value) {
    Node* target = findById(id);
    if (target == nullptr) {
        return UpdateResult::NotFound;
    }
    if (!idsEqual(value.idRute, id) && findById(value.idRute) != nullptr) {
        return UpdateResult::DuplicateId;
    }
    target->data = value;
    return UpdateResult::Updated;
}

bool LinkedList::removeById(const std::string& id) {
    Node* previous = nullptr;
    Node* current = head_;
    while (current != nullptr && !idsEqual(current->data.idRute, id)) {
        previous = current;
        current = current->next;
    }
    if (current == nullptr) {
        return false;
    }
    if (previous == nullptr) {
        head_ = current->next;
    } else {
        previous->next = current->next;
    }
    if (current == tail_) {
        tail_ = previous;
    }
    delete current;
    --count_;
    return true;
}

bool LinkedList::removeHead() {
    if (head_ == nullptr) {
        return false;
    }
    Node* oldHead = head_;
    head_ = head_->next;
    if (head_ == nullptr) {
        tail_ = nullptr;
    }
    delete oldHead;
    --count_;
    return true;
}

bool LinkedList::removeTail() {
    if (head_ == nullptr) {
        return false;
    }
    if (head_ == tail_) {
        return removeHead();
    }
    Node* previous = head_;
    while (previous->next != tail_) {
        previous = previous->next;
    }
    delete tail_;
    tail_ = previous;
    tail_->next = nullptr;
    --count_;
    return true;
}

void LinkedList::clear() {
    Node* current = head_;
    while (current != nullptr) {
        Node* next = current->next;
        delete current;
        current = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    count_ = 0;
}

void LinkedList::print(std::ostream& out) const {
    if (head_ == nullptr) {
        out << "(list kosong)\n";
        return;
    }
    for (Node* current = head_; current != nullptr; current = current->next) {
        out << formatCandidate(current->data) << '\n';
    }
}

void LinkedList::printPointers(std::ostream& out) const {
    out << "head=" << static_cast<const void*>(head_)
        << " tail=" << static_cast<const void*>(tail_)
        << " count=" << count_ << '\n';
    for (Node* current = head_; current != nullptr; current = current->next) {
        out << "node id=" << current->data.idRute
            << " addr=" << static_cast<const void*>(current)
            << " next=" << static_cast<const void*>(current->next) << '\n';
    }
}

}
