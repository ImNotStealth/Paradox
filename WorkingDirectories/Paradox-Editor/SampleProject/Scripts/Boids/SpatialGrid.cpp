#include "SpatialGrid.h"

void SpatialGrid::Configure(float width, float height, float cellSize)
{
	cellSize = std::max(cellSize, 0.001f);
	if (cellSize == m_CellSize && width == m_Width && height == m_Height)
		return;

	m_Width = width; m_Height = height; m_CellSize = cellSize;
	m_Columns = std::max(1, (int)std::ceil(width / cellSize));
	m_Rows = std::max(1, (int)std::ceil(height / cellSize));
	m_Cells.assign((size_t)m_Columns * m_Rows, {});
}

void SpatialGrid::Rebuild(const std::vector<glm::vec2>& positions)
{
	for (auto& cell : m_Cells)
		cell.clear();
	for (int i = 0; i < (int)positions.size(); ++i)
		m_Cells[CellY(positions[i].y) * m_Columns + CellX(positions[i].x)].push_back(i);
}

int SpatialGrid::Neighbors(int c, int count, int out[3])
{
	int n = 0;
	for (int d = -1; d <= 1; ++d)
	{
		const int v = (c + d + count) % count;
		bool dup = false;
		for (int k = 0; k < n; ++k) dup |= (out[k] == v);
		if (!dup) out[n++] = v;
	}
	return n;
}
