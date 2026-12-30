#include "Params.h"
#include <cstring>
namespace qp {
const std::array<ParamDef, P::Count> kParams = {{
#define X(e, id, name, type, lo, hi, def, ch, fl) ParamDef{id, name, PType::type, lo, hi, def, ch, fl},
    QP_SEQ_PARAMS(X)
#undef X
}};
ParamArray defaultParams() {
    ParamArray a{};
    for (size_t i = 0; i < a.size(); ++i) a[i] = kParams[i].def;
    return a;
}
int findParam(const char* id) {
    for (int i = 0; i < P::Count; ++i) if (!std::strcmp(kParams[size_t(i)].id, id)) return i;
    return -1;
}
}
