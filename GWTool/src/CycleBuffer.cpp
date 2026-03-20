#include "CycleBuffer.h"

CycleBuffer::CycleBuffer(uint32_t capacity)
{
    m_capacity = capacity;
    m_buf = new uint8_t[m_capacity];
    ClearBuffer();
}

CycleBuffer::~CycleBuffer()
{
    delete[] m_buf;
    m_buf = nullptr;
}

void CycleBuffer::ClearBuffer()
{
    m_mtx.lock();
    m_head = 0;
    m_tail = 0;
    m_mtx.unlock();
}

uint32_t CycleBuffer::getLength()
{
    if (m_head <= m_tail)
    {
        return m_tail - m_head;
    }
    else
    {
        return m_capacity + m_tail - m_head;
    }
}

bool CycleBuffer::push(uint8_t* elements, uint32_t size)
{
    m_mtx.lock();

    if (size > m_capacity)
    {
        //logWarning("[%s] write data size > buffer capacity, only write last %d Bytes\n", OUTPUT_TAG, m_capacity);
        elements += (size - m_capacity);
        size = m_capacity;
    }

    int len = getLength();
    if (len + size > m_capacity)
    {
        m_mtx.unlock();
        return false;
    }

    int leftcount = m_capacity - m_tail;
    if (leftcount > size)
    {
        memcpy(m_buf + m_tail, elements, size);
        m_tail += size;
    }
    else
    {
        memcpy(m_buf + m_tail, elements, leftcount);
        m_tail = size - leftcount;
        if (m_head < size - leftcount)
        {
            m_head = (m_tail + 1) % m_capacity;
        }
        memcpy(m_buf, elements + leftcount, m_tail);
    }

    m_mtx.unlock();

    return true;
}

bool CycleBuffer::pop(uint32_t size)
{
    m_mtx.lock();

    int len = getLength();
    if (len >= size)
    {
        m_head = (m_head + size) % m_capacity;
    }
    else
    {
        m_head = m_tail;
    }

    m_mtx.unlock();
    return true;
}

bool CycleBuffer::copyData(uint8_t* elements, uint32_t& size, uint32_t max)
{
    m_mtx.lock();
    uint32_t head = m_head;
    uint32_t len = getLength();
    if (max < len)
    {
        len = max;
    }

    int leftcount = m_capacity - head;
    if (leftcount >= len)
    {
        memcpy(elements, m_buf + head, len);
    }
    else
    {
        memcpy(elements, m_buf + head, leftcount);
        memcpy(elements + leftcount, m_buf, len - leftcount);
    }

    size = len;

    m_mtx.unlock();

    return (0 != size);
}
