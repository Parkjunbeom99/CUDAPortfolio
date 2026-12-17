#pragma once

#include "Ray.h"


//자유 시점 카메라
//Lookfrom -> 카메라 위치
//lookat -> 바라보는 지점
//vup->월드의 업 벡터
//vfov-> 수직 시야각
//aspect-> 가로/세로 비율


//렌즈 위의 랜덤 점 생성
//피사계 심도에서 레이 원점을 랜덤하게 흩뜨리는데 사용
__device__ inline Vector3 RandomInUnitDesk(curandState* randState)
{

	Vector3 p;
	do
	{
		p = 2.0 * Vector3(curand_uniform(randState), curand_uniform(randState), 0.0) - Vector3(1.0, 1.0, 0.0);
	} while (Dot(p, p) >= 1.0);

	return p;
}

//피사계 심도
//aperture(조리개)-> 클수록 배경 흐림
//focusDist -> 해당 거리에서만 선명함
//레이 원점을 렌즈 원반 위의 랜덤 점으로 오프셋해서 
//focusDist위의 물체만 선명하도록 

class Camera
{
public:
	__device__ Camera()
	{
		mLowerLeftCorner = Vector3(-2.0, -1.0, -1.0);
		mHorizontal = Vector3(4.0, 0.0, 0.0);
		mVertical = Vector3(0.0, 2.0, 0.0);
		mOrigin = Vector3(0.0, 0.0, 0.0);

	}


	__device__ Camera(
		Point3 lookfrom,
		Point3 lookat,
		Vector3 vup,
		double vfov,
		double aspect,
		double aperture,
		double focusDist
	)
	{

		mLensRadius = aperture / 2.0;
		//vfov를 라디안으로 변환하여 뷰높이 계산
		double theta = vfov * 3.14159265358979323846 / 180.0;
		double halfHeight = tan(theta / 2.0);
		double halfWidth = aspect * halfHeight;

		//카메라 좌표계 기저 벡터
		mW = UnitVector(lookfrom - lookat);
		mU = UnitVector(Cross(vup, mW));
		mV = Cross(mW, mU);

		mOrigin = lookfrom;

		mLowerLeftCorner = mOrigin - halfWidth * focusDist* mU - halfHeight  *focusDist* mV - focusDist * mW;
		mHorizontal = 2.0 * halfWidth * focusDist* mU;
		mVertical = 2.0 * halfHeight * focusDist* mV;


	}

	//피사계 심도가 적용된 레이 생성
	//렌즈 위의 랜덤 점에서 초점 평면의 목표 지점으로 레이 
	__device__ Ray GetRay(double u, double v, curandState* randState) const
	{
		Vector3 rd = mLensRadius * RandomInUnitDesk(randState);
		Vector3 offset = mU * rd.X() + mV * rd.Y();

		return Ray(
			mOrigin + offset,
			mLowerLeftCorner + u * mHorizontal + v * mVertical - mOrigin - offset
		);

	}
private:
	Vector3 mOrigin;
	Vector3 mLowerLeftCorner;
	Vector3 mHorizontal;
	Vector3 mVertical;
	Vector3 mW;
	Vector3 mU;
	Vector3 mV;

	double mLensRadius;
};