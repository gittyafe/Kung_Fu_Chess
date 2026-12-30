#pragma once

namespace kfchess {

// Builds one visitor for std::visit out of a lambda per type.
template <class... Ts>
struct Overloaded : Ts... {
    using Ts::operator()...;
};

}  // namespace kfchess
