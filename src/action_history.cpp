#include "action_history.h"

#include <ostream>
#include <utility>

namespace k07 {

ActionStack::~ActionStack() {
    clear();
}

bool ActionStack::push(ActionKind kind, const std::string& detail,
                       const std::vector<Candidate>& before) {
    if (isFull()) {
        return false;
    }
    ActionNode* node = new ActionNode;
    node->record.kind = kind;
    node->record.detail = detail;
    node->record.before = before;
    node->next = top_;
    top_ = node;
    ++size_;
    return true;
}

bool ActionStack::pop(ActionRecord& out) {
    if (top_ == nullptr) {
        return false;
    }
    ActionNode* oldTop = top_;
    out = std::move(oldTop->record);
    top_ = top_->next;
    delete oldTop;
    --size_;
    return true;
}

const ActionRecord* ActionStack::peek() const {
    return top_ == nullptr ? nullptr : &top_->record;
}

void ActionStack::clear() {
    while (top_ != nullptr) {
        ActionNode* next = top_->next;
        delete top_;
        top_ = next;
    }
    size_ = 0;
}

std::string actionKindToString(ActionKind kind) {
    switch (kind) {
        case ActionKind::Add:
            return "TAMBAH";
        case ActionKind::Update:
            return "UBAH";
        case ActionKind::Delete:
            return "HAPUS";
        case ActionKind::Load:
            return "MUAT";
    }
    return "AKSI";
}

std::vector<Candidate> snapshotCandidates(const LinkedList& list) {
    std::vector<Candidate> snapshot;
    for (const Node* current = list.head(); current != nullptr;
         current = current->next) {
        snapshot.push_back(current->data);
    }
    return snapshot;
}

void restoreCandidates(LinkedList& list,
                       const std::vector<Candidate>& snapshot) {
    list.clear();
    for (const Candidate& candidate : snapshot) {
        list.append(candidate);
    }
}

bool undoLastAction(ActionStack& history, LinkedList& list,
                    std::string& message) {
    ActionRecord record;
    if (!history.pop(record)) {
        message = "Riwayat aksi kosong; tidak ada yang bisa di-undo.";
        return false;
    }
    restoreCandidates(list, record.before);
    message = "Undo " + actionKindToString(record.kind) + ": " + record.detail +
              ". Jumlah node: " + std::to_string(list.count()) + ".";
    return true;
}

void ActionStack::print(std::ostream& out) const {
    out << "Riwayat aksi (stack LIFO manual, terbaru di atas): " << size_ << '/'
        << kActionHistoryCapacity << '\n';
    if (top_ == nullptr) {
        out << "(riwayat kosong)\n";
        return;
    }
    int position = 1;
    for (const ActionNode* current = top_; current != nullptr;
         current = current->next) {
        out << position << ". " << actionKindToString(current->record.kind)
            << " | " << current->record.detail << '\n';
        ++position;
    }
}

void printActionHistory(std::ostream& out, const ActionStack& history) {
    history.print(out);
}

}
