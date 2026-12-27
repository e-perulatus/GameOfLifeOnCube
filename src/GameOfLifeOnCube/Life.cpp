#include "Life.h"

#include <cstring>

namespace Gol3d {

namespace {

    // 左右の端がつながった1マスずらし
    template <typename Row>
    inline Row ShiftUp(Row row) noexcept
    {
        return row << 1 | row >> (sizeof(Row) * 8 - 1);
    }
    template <typename Row>
    inline Row ShiftDown(Row row) noexcept
    {
        return row >> 1 | row << (sizeof(Row) * 8 - 1);
    }

    template <typename Row>
    inline Row Majority(Row a, Row b, Row c) noexcept
    {
        return (a & b) | (c & (a ^ b));
    }

    // 1行の次の世代。ビットごとに独立した足し算 (全加算器) を、1行のマスで同時に行う
    template <typename Row>
    Row NextRow(Row up, Row row, Row down) noexcept
    {
        const Row ul = ShiftUp(up), ur = ShiftDown(up);
        const Row ml = ShiftUp(row), mr = ShiftDown(row);
        const Row dl = ShiftUp(down), dr = ShiftDown(down);

        // 上3マス、左右2マス、下3マスをそれぞれ2桁の2進数で数える (one が1の位、two が2の位)
        const Row one0 = ul ^ up ^ ur,     two0 = Majority(ul, up, ur);
        const Row one1 = ml ^ mr,          two1 = ml & mr;
        const Row one2 = dl ^ down ^ dr,   two2 = Majority(dl, down, dr);

        // 1の位どうしを足す。繰り上がりは2の位
        const Row one = one0 ^ one1 ^ one2;
        const Row two3 = Majority(one0, one1, one2);

        // 2の位の4つのうち、ちょうど1つが立っていれば合計は2か3
        const Row isTwoOrThree =
            (two0 ^ two1 ^ two2 ^ two3) & ~((two0 & two1) | (two2 & two3));

        // 3なら生まれるか生き続け、2なら生きているマスだけが生き続ける
        return isTwoOrThree & (one | row);
    }

}

    template <typename Row>
    BasicLife<Row>::BasicLife(GlowBuffer& glow, long seed) noexcept
    : m_Glow(glow)
    , m_Rnd(seed)
    {
        Randomize();
    }

    template <typename Row>
    void BasicLife<Row>::Randomize() noexcept
    {
        for (int face = 0; face < FaceCount; face++)
        {
            for (int y = 0; y < Size; y++)
            {
                Row row = 0;
                for (int x = 0; x < Size; x++)
                {
                    const bool alive = (m_Rnd() % 100) < 10;
                    row |= static_cast<Row>(alive) << x;
                    m_Glow[face][y * Size + x] = alive ? GlowBorn : 0;
                }
                m_Alive[face][y] = row;
                m_Lit[face][y] = row;
                m_Changed[face][y] = ~Row(0);
            }
        }
    }

    template <typename Row>
    void BasicLife<Row>::Next() noexcept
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

    template <typename Row>
    void BasicLife<Row>::UpdateGlow(int face, int y, Row was, Row is) noexcept
    {
        Row lit = 0;
        Row changed = 0;

        // 生きているか、まだ光っているマスだけを順に取り出す。盤面の大半は暗いままなので速い
        for (Row rest = is | m_Lit[face][y]; rest != 0; rest &= rest - 1)
        {
            const int x = __builtin_ctzll(rest);
            const Row bit = Row(1) << x;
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

    template class BasicLife<uint64_t>;
    template class BasicLife<uint32_t>;

}
