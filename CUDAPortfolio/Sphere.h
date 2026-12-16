#pragma once

#include"Hittable.h"

class Sphere : public Hittable
{
public:
	__device__ Sphere(){}
	__device__ Sphere(const Point3& center, double radius)
		:mCenter(center), mRadius(radius)
	{

	}

	__device__ bool Hit(const Ray& ray, double tMin, double tMax, HitRecord& hitRecord) const override
	{
		Vector3 oc = ray.Origin() - mCenter;
		double a = Dot(ray.Direction(), ray.Direction());
		double b = Dot(oc, ray.Direction());
		double c = Dot(oc, oc) - mRadius * mRadius;
		double discriminant = b * b - a * c;

		if (discriminant > 0.0)
		{
			double temp = (-b - sqrt(discriminant)) / a;

			if (temp < tMax && temp > tMin)
			{
				hitRecord.t = temp;
				hitRecord.p = ray.At(hitRecord.t);
				hitRecord.normal = (hitRecord.p - mCenter) / mRadius;
				return true;
			}


			temp = (-b + sqrt(discriminant)) / a;
			if (temp < tMax && temp > tMin)
			{
				hitRecord.t = temp;
				hitRecord.p = ray.At(hitRecord.t);
				hitRecord.normal = (hitRecord.p - mCenter) / mRadius;
				return true;
			}
		}

		
		return false;
	}

private:
	Point3 mCenter;
	double mRadius;

};