//app/SceneStack.cpp
#include "app/SceneStack.hpp"
#include <utility>

void SceneStack::push(std::unique_ptr<Scene> s) {
    pending_.push_back(Op{ OpType::Push, std::move(s) });
}
void SceneStack::pop() {
    pending_.push_back(Op{ OpType::Pop, nullptr });
}
void SceneStack::replace(std::unique_ptr<Scene> s) {
    pending_.push_back(Op{ OpType::Replace, std::move(s) });
}

void SceneStack::flush() {
    // Move the queue out first: applying an op destroys scenes, and nothing
    // may queue into the vector we are iterating.
    std::vector<Op> ops;
    ops.swap(pending_);
    for (auto& op : ops) {
        switch (op.type) {
            case OpType::Push:
                stack_.push_back(std::move(op.scene));
                break;
            case OpType::Pop:
                if (!stack_.empty()) stack_.pop_back();
                break;
            case OpType::Replace:
                if (!stack_.empty()) stack_.pop_back();
                stack_.push_back(std::move(op.scene));
                break;
        }
    }
}

void SceneStack::update(AppContext& ctx, const std::vector<Intent>& intents) {
    flush();
    if (stack_.empty()) return;
    stack_.back()->update(ctx, intents);
    flush();
}

void SceneStack::draw(AppContext& ctx) {
    if (stack_.empty()) return;
    size_t first = stack_.size() - 1;
    while (first > 0 && stack_[first]->isOverlay()) --first;
    for (size_t i = first; i < stack_.size(); ++i)
        stack_[i]->draw(ctx, i + 1 == stack_.size());
}
