#pragma once

#include "Hittable.h"

class HittableList : public Hittable
{
public:
	__device__ HittableList(){}

	__device__ HittableList(Hittable** list, int count)
		:mList(list), mCount(count)
	{

	}

	__device__ bool Hit(const Ray& ray, double tMin, double tMax, HitRecord& hitRecord) const override
	{
		HitRecord tempRecord;
		bool bHitAnything = false;
		double closestSoFar = tMax;

		for (int i = 0; i < mCount; i++)
		{
			if (mList[i]->Hit(ray, tMin, closestSoFar, tempRecord))
			{
				bHitAnything = true;
				closestSoFar = tempRecord.t;
				hitRecord = tempRecord;
			}
		}

		return bHitAnything;
	}

private:
	Hittable** mList;
	int mCount;
};