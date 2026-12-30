#pragma once
#include "../Core/Model.h"
#include <memory>
namespace qp::factory {
int count();
const char* name(int i);
std::unique_ptr<Project> make(int i);
}
