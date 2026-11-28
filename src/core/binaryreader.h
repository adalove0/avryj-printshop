
#pragma once

#include <QByteArrayView>
#include <QtEndian>
#include <bit>
#include <stdexcept>

namespace avryj_printshop {

class BinaryReader
{
public:
    explicit BinaryReader(QByteArrayView data)
        : m_data(data)
    {
    }

    qsizetype size() const noexcept
    {
        return m_data.size();
    }

    QByteArrayView bytes(
        qsizetype offset,
        qsizetype count) const
    {
        if (offset < 0 ||
            count < 0 ||
            offset > size() ||
            count > size() - offset)
        {
            throw std::out_of_range(
                "Binary read outside buffer");
        }

        return m_data.sliced(offset, count);
    }

    quint8 u8(qsizetype offset) const
    {
        return static_cast<quint8>(
            bytes(offset, 1)[0]);
    }

    quint16 u16(qsizetype offset) const
    {
        return qFromLittleEndian<quint16>(
            bytes(offset, 2).data());
    }

    quint32 u24(qsizetype offset) const
    {
        const auto data = bytes(offset, 3);

        return quint32(quint8(data[0]))
             | (quint32(quint8(data[1])) << 8)
             | (quint32(quint8(data[2])) << 16);
    }

    quint32 u32(qsizetype offset) const
    {
        return qFromLittleEndian<quint32>(
            bytes(offset, 4).data());
    }

    qint32 i32(qsizetype offset) const
    {
        return qFromLittleEndian<qint32>(
            bytes(offset, 4).data());
    }

    quint64 u64(qsizetype offset) const
    {
        return qFromLittleEndian<quint64>(
            bytes(offset, 8).data());
    }

    double f64(qsizetype offset) const
    {
        return std::bit_cast<double>(u64(offset));
    }
    
private:
    QByteArrayView m_data;
};

}
