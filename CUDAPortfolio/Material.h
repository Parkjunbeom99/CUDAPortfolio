#pragma once

#include "Hittable.h"
#include"Ray.h"
#include<curand_kernel.h>

struct HitRecord;

//cuRand를 이용해 구 내부의 랜덤 점 생성 
__device__ inline Vector3 RandomInUnitSphere(curandState* localRandState)
{
	Vector3 p;
	do
	{
		p = 2.0 * Vector3(curand_uniform(localRandState),
			curand_uniform(localRandState),
			curand_uniform(localRandState)) - Vector3(1.0, 1.0, 1.0);

	} while (p.LengthSquared() >= 1.0);
	return p;
}

class Material
{
public :
	__device__ virtual bool Scatter(const Ray& rayIn, const HitRecord& hitRecord, Color& attenuation, Ray& scattered, curandState* randState)const = 0;

};

class Lambertian : public Material
{
public:
	__device__ Lambertian(const Color& albedo)
		:mAlbedo(albedo)
	{

	}

	__device__ bool Scatter(const Ray& rayIn, const HitRecord& hitRecord, Color& attenuation, Ray& scattered, curandState* randState)const override
	{
		Vector3 target = hitRecord.p + hitRecord.normal + RandomInUnitSphere(randState);
		scattered = Ray(hitRecord.p, target - hitRecord.p);
		attenuation = mAlbedo;
		return true;
	}

private:
	Color mAlbedo;
};

