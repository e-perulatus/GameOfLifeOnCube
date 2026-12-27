#include "Life.h"

#include <cstring>

namespace Gol3d {

namespace {

    // 左右の端がつながった1マスずらし
    inline uint64_t ShiftUp(uint64_t row) noexcept
    {
        return row << 1 | row >> 63;
    }
    inline uint64_t ShiftDown(uint64_t row) noexcept
    {
        return row >> 1 | row << 63;
    }

    inline uint64_t Majority(uint64_t a, uint64_t b, uint64_t c) noexcept
    {
        return (a & b) | (c & (a ^ b));
    }

    // 1行 (64マス) の次の世代。ビットごとに独立した足し算 (全加算器) を64マス同時に行う
    uint64_t NextRow(uint64_t up, uint64_t row, uint64_t down) noexcept
    {
        const uint64_t ul = ShiftUp(up), ur = ShiftDown(up);
        const uint64_t ml = ShiftUp(row), mr = ShiftDown(row);
        const uint64_t dl = ShiftUp(down), dr = ShiftDown(down);

        // 上3マス、左右2マス、下3マスをそれぞれ2桁の2進数で数える (one が1の位、two が2の位)
        const uint64_t one0 = ul ^ up ^ ur,     two0 = Majority(ul, up, ur);
        const uint64_t one1 = ml ^ mr,          two1 = ml & mr;
        const uint64_t one2 = dl ^ down ^ dr,   two2 = Majority(dl, down, dr);

        // 1の位どうしを足す。繰り上がりは2の位
        const uint64_t one = one0 ^ one1 ^ one2;
        const uint64_t two3 = Majority(one0, one1, one2);

        // 2の位の4つのうち、ちょうど1つが立っていれば合計は2か3
        const uint64_t isTwoOrThree =
            (two0 ^ two1 ^ two2 ^ two3) & ~((two0 & two1) | (two2 & two3));

        // 3なら生まれるか生き続け、2なら生きているマスだけが生き続ける
        return isTwoOrThree & (one | row);
    }

}

    Life::Life(GlowBuffer& glow, long seed) noexcept
    : m_Glow(glow)
    , m_Rnd(seed)
    {
        Randomize();
    }

    void Life::Randomize() noexcept
    {
        for (int face = 0; face < FaceCount; face++)
        {
            for (int y = 0; y < Size; y++)
            {
                uint64_t row = 0;
                for (int x = 0; x < Size; x++)
                {
                    const bool alive = (m_Rnd() % 100) < 10;
                    row |= static_cast<uint64_t>(alive) << x;
                    m_Glow[face][y * Size + x] = alive ? GlowBorn : 0;
                }
                m_Alive[face][y] = row;
                m_Lit[face][y] = row;
                m_Changed[face][y] = ~0ULL;
            }
        }
    }

    void Life::Next() noexcept
    {
        if (m_RandomizeRequested)
        {
            Randomize();
            m_RandomizeRequested = false;
            return;
        }
        if (m_Paused)
        {
            std::memset(m_Changed, 0, sizeof(m_Changed));
            return;
        }

        for (int face = 0; face < FaceCount; face++)
        {
            Board next;
            for (int y = 0; y < Size; y++)
            {
                const Board& now = m_Alive[face];
                next[y] = NextRow(now[(y - 1) & (Size - 1)], now[y], now[(y + 1) & (Size - 1)]);
            }
            for (int y = 0; y < Size; y++)
            {
                UpdateGlow(face, y, m_Alive[face][y], next[y]);
            }
            std::memcpy(m_Alive[face], next, sizeof(next));
        }
    }

    void Life::UpdateGlow(int face, int y, uint64_t was, uint64_t is) noexcept
    {
        uint64_t lit = 0;
        uint64_t changed = 0;

        // 生きているか、まだ光っているマスだけを順に取り出す。盤面の大半は暗いままなので速い
        for (uint64_t rest = is | m_Lit[face][y]; rest != 0; rest &= rest - 1)
        {
            const int x = __builtin_ctzll(rest);
            const uint64_t bit = 1ULL << x;
            uint8_t& glow = m_Glow[face][y * Size + x];

            uint8_t next;
            if (is & bit)
            {
                next = !(was & bit) ? GlowBorn : glow > GlowAlive ? glow - 1 : GlowAlive;
            }
            else
            {
                next = (was & bit) ? GlowDied : glow - 1;
            }

            if (next != glow)
            {
                glow = next;
                changed |= bit;
            }
            if (next != 0)
            {
                lit |= bit;
            }
        }

        m_Lit[face][y] = lit;
        m_Changed[face][y] = changed;
    }

    void Life::SetState(int state) noexcept
    {
        switch (state)
        {
            case 0:
                m_Paused = false;
                return;
            case 1:
                m_Paused = true;
                return;
            case 2:
                m_RandomizeRequested = true;
                return;
            default:
                return;
        }
    }

}
