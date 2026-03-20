/**
* @file         CycleBuffer.h
* @brief        Cycle buffer for data.
* @details
* @author       xu.qiang@zlingsmart.com
* @date         2023-8-10
* @version      v0.0.1
* @copyright    Copyright (c) 2022, zlingsmart Corporation.
**********************************************************************************
* @attention
*
* @par modity log:
* <table>
* <tr><th>Date        <th>Version  <th>Author    <th>Description
* <tr><td>2022/02/10  <td>v0.0.1   <td>          <td>Create
* </table>
*
**********************************************************************************
*/
#ifndef CYCLEBUFFER_H
#define CYCLEBUFFER_H
#include <stdint.h>
#include <mutex>

class CycleBuffer
{
public:
    CycleBuffer(const CycleBuffer& buf) = delete;
    CycleBuffer& operator=(const CycleBuffer& buf) = delete;
    explicit CycleBuffer(uint32_t capacity);
    virtual ~CycleBuffer();
    void ClearBuffer();
    bool push(uint8_t* elements, uint32_t size);
    bool pop(uint32_t size);
    bool copyData(uint8_t* elements, uint32_t& size, uint32_t max);
private:
    uint32_t getLength();
private:
    uint8_t *m_buf;
    uint32_t m_capacity;
    uint32_t m_head;
    uint32_t m_tail;
    std::mutex m_mtx;
};
#endif // CYCLEBUFFER_H
