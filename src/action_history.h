#ifndef K07_ACTION_HISTORY_H
#define K07_ACTION_HISTORY_H

#include "candidate.h"
#include "linked_list.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace k07 {

enum class ActionKind {
    Add,
    Update,
    Delete,
    Load
};

constexpr int kActionHistoryCapacity = 100;

struct ActionRecord {
    ActionKind kind = ActionKind::Add;
    std::string detail;
    std::vector<Candidate> before;
};

struct ActionNode {
    ActionRecord record;
    ActionNode* next = nullptr;
};

class ActionStack {
public:
    ActionStack() = default;
    ~ActionStack();

    ActionStack(const ActionStack&) = delete;
    ActionStack& operator=(const ActionStack&) = delete;

    bool push(ActionKind kind, const std::string& detail,
              const std::vector<Candidate>& before);
    bool pop(ActionRecord& out);
    const ActionRecord* peek() const;
    bool isEmpty() const { return top_ == nullptr; }
    bool isFull() const { return size_ >= kActionHistoryCapacity; }
    int size() const { return size_; }
    int capacity() const { return kActionHistoryCapacity; }
    void clear();
    void print(std::ostream& out) const;

private:
    ActionNode* top_ = nullptr;
    int size_ = 0;
};

std::string actionKindToString(ActionKind kind);

std::vector<Candidate> snapshotCandidates(const LinkedList& list);

void restoreCandidates(LinkedList& list,
                       const std::vector<Candidate>& snapshot);

bool undoLastAction(ActionStack& history, LinkedList& list,
                    std::string& message);

void printActionHistory(std::ostream& out, const ActionStack& history);

}

#endif
