#pragma once


#include "Ray.h"
#include "Vector3.h"

class Material;

struct HitRecord
{
	Point3 p;
	Vector3 normal;
	double t;
	Material* MaterialPtr;
};

class Hittable
{
public:
	__device__ virtual bool Hit(const Ray& ray, double tMin, double tMax, HitRecord& rec) const = 0;
};