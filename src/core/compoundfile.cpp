#include <avryj-printshop/compoundfile.h>

#include <QFile>
#include <gsf/gsf.h>

#include <memory>
#include <stdexcept>

namespace {

struct GObjectDeleter
{
    void operator()(gpointer object) const noexcept
    {
        if (object)
            g_object_unref(object);
    }
};

template<typename T>
using GsfPtr = std::unique_ptr<T, GObjectDeleter>;

constexpr qsizetype MaxSize = 256 * 1024 * 1024;

void initializeGsf()
{
    static const bool initialized = [] {
        gsf_init();
        return true;
    }();

    Q_UNUSED(initialized);
}

}

namespace avryj_printshop {

QByteArray CompoundFile::readStream(
    const QString &filePath,
    const QByteArray &streamName)
{
    initializeGsf();

    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly))
        throw std::runtime_error(
            file.errorString().toStdString());

    QByteArray bytes = file.read(MaxSize + 1);

    if (file.error() != QFileDevice::NoError)
        throw std::runtime_error(
            file.errorString().toStdString());

    if (bytes.isEmpty() || bytes.size() > MaxSize)
        throw std::runtime_error("Invalid file size");

    GsfPtr<GsfInput> input(
        gsf_input_memory_new(
            reinterpret_cast<const guint8 *>(
                bytes.constData()),
            bytes.size(),
            FALSE
        )
    );

    if (!input)
        throw std::runtime_error("Cannot create input");

    GsfPtr<GsfInfile> root(
        gsf_infile_msole_new(input.get(), nullptr)
    );

    if (!root)
        throw std::runtime_error(
            "Invalid OLE compound file");

    GsfPtr<GsfInput> stream(
        gsf_infile_child_by_name(
            root.get(),
            streamName.constData()
        )
    );

    if (!stream)
        throw std::runtime_error("Stream not found");

    const auto size = gsf_input_size(stream.get());

    if (size < 0 || size > MaxSize)
        throw std::runtime_error("Invalid stream size");

    if (size == 0)
        return {};

    QByteArray result(size, '\0');

    if (!gsf_input_read(
            stream.get(),
            size,
            reinterpret_cast<guint8 *>(result.data())))
    {
        throw std::runtime_error("Cannot read stream");
    }

    return result;
}

}
