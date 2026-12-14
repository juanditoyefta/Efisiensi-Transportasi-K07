#ifndef K07_SEARCH_H
#define K07_SEARCH_H

#include "linked_list.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace k07 {

bool equalsIgnoreCase(const std::string& left, const std::string& right);

bool containsIgnoreCase(const std::string& haystack, const std::string& needle);

std::vector<Node*> linearSearchById(const LinkedList& list,
                                    const std::string& id);

std::vector<Node*> linearSearchByName(const LinkedList& list,
                                      const std::string& keyword);

std::vector<Node*> linearSearchByKeyword(const LinkedList& list,
                                         const std::string& keyword);

void printSearchResults(std::ostream& out,
                        const std::vector<Node*>& results,
                        const std::string& keyword);

}

#endif
