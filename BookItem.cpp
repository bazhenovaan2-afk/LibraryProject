#include "BookItem.hpp"

std::ostream& operator<<(std::ostream& os, const BookItem& item) {
    item.print(os);
    return os;
}
