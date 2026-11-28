#pragma once

#include <iosfwd>

struct Value;

void write_yaml(std::ostream& output, const Value& value);
