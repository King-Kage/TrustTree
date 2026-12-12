#pragma once
#include <string>
#include <vector>
#include "textManip.h"

// The official list of categories. Add/Edit only accept names that are in here.
class CategoryList {
    std::vector<std::string> names;
public:
    bool has(const std::string& name) const {
        std::string wanted = toSentenceCase(name);          // "FOOD", "food" -> "Food"
        for (size_t i = 0; i < names.size(); i++) {
            if (names[i] == wanted) return true;
        }
        return false;
    }

    bool add(const std::string& name) {
        std::string clean = toSentenceCase(name);
        if (clean.empty() || has(clean)) return false;
        names.push_back(clean);
        return true;
    }

    int count() const { return (int)names.size(); }
    const std::string& at(int i) const { return names[i]; }
};