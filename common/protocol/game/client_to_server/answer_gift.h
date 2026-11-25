#ifndef __ANSWER_GIFT_H__
#define __ANSWER_GIFT_H__

#include <cstdint>


enum class AnswerType : uint8_t { REFUSE = 0x00, ACCEPT = 0x01 };

struct AnswerGiftDTO {
    uint16_t gift_id;  // el regalo que acepta (un jugador puede tener muchos regalos pendientes)
    AnswerType answer;

    AnswerGiftDTO(const uint16_t& gift_id, const AnswerType& answer):
            gift_id(gift_id), answer(answer) {}
};

#endif  // __ANSWER_GIFT_H__
