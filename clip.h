#pragma once
#pragma once
#include <vector>
#include "types.h"

std::vector<Vertex> clipTriangle(const Vertex& a, const Vertex& b, const Vertex& c);
std::vector<Vertex> clipLine(const Vertex& a, const Vertex& b);