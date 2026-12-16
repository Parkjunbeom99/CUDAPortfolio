#pragma once


#include "Ray.h"
#include "Vector3.h"

class Material;

struct HitRecord
{
	Point3 p;
	Vector3 normal;
	double t;
	bool bFrontface;
	Material* MaterialPtr;

	//레이 방향과 외부 법선으로 앞뒤 판정
	//법선은 항상 레이의 반대 방향
	__device__ void SetFaceNormal(const Ray& ray, const Vector3& outwardNormal)
	{
		bFrontface = Dot(ray.Direction(), outwardNormal) < 0.0;
		normal = bFrontface ? outwardNormal : -outwardNormal;
	}
};

class Hittable
{
public:
	__device__ virtual bool Hit(const Ray& ray, double tMin, double tMax, HitRecord& rec) const = 0;
};