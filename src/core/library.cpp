#include <QString>
#include <gsf/gsf.h>

namespace printworks {

QString libraryVersion()
{
    return QStringLiteral("0.1.0");
}

void initialize()
{
    gsf_init();
}

} // namespace printworks
