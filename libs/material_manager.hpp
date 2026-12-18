#pragma once
#include <string>
#include <array>
#include <fstream>
#include <iostream>

struct TextureMaterial
{
	int id {};
	int size {1};

	wchar_t* imageFilePath;
};

enum imageProcGenBase
{
	NOISE,
	HORIZONTAL_LINES,
	DIAGONAL_LINES,
	GRID,
};

enum imageProcGenOperand
{
	INVERT,
	BLUR,
};

struct OptimisedMaterial
{
	int id {};
	int size {1};

	imageBase base;
	vector<imageOperand> operands;
};

std::vector<OptimisedMaterial> optimisedMaterialList{};

inline int loadOptimisedMaterialIntoMemory(OptimisedMaterial* material)
{
	
}