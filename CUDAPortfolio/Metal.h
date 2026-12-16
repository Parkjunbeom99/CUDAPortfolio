#pragma once

#include "Material.h"

class Metal : public Material
{
public:
	__device__ Metal(const Color& albedo, double fuzz)
		:mAlbedo(albedo) , mFuzz(fuzz< 1 ? fuzz :1)
	{


	}

	__device__ bool Scatter(const Ray& rayIn, const HitRecord& hitRecord, Color& attenuation, Ray& scattered, curandState* randState)const override
	{
		Vector3 reflected = Reflect(UnitVector(rayIn.Direction()), hitRecord.normal);
		scattered = Ray(hitRecord.p, reflected + mFuzz * RandomInUnitSphere(randState));
		attenuation = mAlbedo;
		return (Dot(scattered.Direction(), hitRecord.normal) > 0.0);
	}

private:
	Color mAlbedo;
	double mFuzz;
};

