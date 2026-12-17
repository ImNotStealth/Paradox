#pragma once

#include <Paradox.h>

class SpatialGrid
{
public:
	void Configure(float width, float height, float cellSize);

	void Rebuild(const std::vector<glm::vec2>& positions);

	template<typename Fn>
	void ForEachNearby(const glm::vec2& p, Fn&& fn) const
	{
		if (m_Cells.empty())
			return;

		int xs[3], ys[3];
		const int nx = Neighbors(CellX(p.x), m_Columns, xs);
		const int ny = Neighbors(CellY(p.y), m_Rows, ys);
		for (int y = 0; y < ny; ++y)
		{
			for (int x = 0; x < nx; ++x)
			{
				for (int id : m_Cells[ys[y] * m_Columns + xs[x]])
					fn(id);
			}
		}
	}

private:
	int CellX(float x) const { return std::clamp((int)(x / m_CellSize), 0, m_Columns - 1); }
	int CellY(float y) const { return std::clamp((int)(y / m_CellSize), 0, m_Rows - 1); }

	static int Neighbors(int c, int count, int out[3]);

private:
	float m_Width = 0.f, m_Height = 0.f, m_CellSize = 0.f;
	int m_Columns = 0, m_Rows = 0;
	std::vector<std::vector<int>> m_Cells;
};