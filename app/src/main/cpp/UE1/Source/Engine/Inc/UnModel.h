#pragma pack(push,4) // KHG: restore MSVC /Zp4 uniform 4-byte packing on GCC/Clang for LP64 layout parity (see UnClass.cpp native-size registry)
/*=============================================================================
	UnModel.h: Unreal UModel definition.
	Copyright 1997 Epic MegaGames, Inc. This software is a trade secret.

	Revision history:
		* Created by Tim Sweeney
=============================================================================*/

/*-----------------------------------------------------------------------------
	UModel.
-----------------------------------------------------------------------------*/

//
// Model objects are used for brushes and for the level itself.
//
class ENGINE_API UModel : public UPrimitive
{
	DECLARE_CLASS_WITHOUT_CONSTRUCT(UModel,UPrimitive,0)

	// References.
	UVectors*				Vectors;
	UVectors*				Points;
	UBspNodes*				Nodes;
	UBspSurfs*				Surfs;
	UVerts*					Verts;
	UPolys*					Polys;
	TArray<FLightMapIndex>	LightMap;
	TArray<BYTE>			LightBits;
	TArray<FBox>			Bounds;
	TArray<INT>				LeafHulls;
	TArray<FLeaf>			Leaves;
	TArray<AActor*>			Lights;
	UBitArray*				LeafZone;
	UBitMatrix*				LeafLeaf;

	// Used by brush models, not level models.
	DWORD					MoverLink;
	UBOOL					RootOutside;
	UBOOL					Linked;

	// [KHG] Per-model capabilities for proven occlusion-work skips. Cached on
	// first render and invalidated by Serialize; non-serialized, save-neutral.
	enum EKhgModelCaps
	{
		KHG_CAP_VALID				= 1,
		KHG_CAP_SINGLE_ZONE			= 2,
		KHG_CAP_NO_PORTALS			= 4,
		KHG_CAP_NO_FOG_ZONES		= 8,
		KHG_CAP_NO_RENDER_BOUNDS	= 16,
		KHG_CAP_NO_SKY_ZONES		= 32
	};
	DWORD					KhgCaps;

	// Constructors.
	UModel()
	: RootOutside(1)
	, KhgCaps(0)
	{}
	UModel( ABrush* Owner, UBOOL InRootOutside=1 );

	// UObject interface.
	void Serialize( FArchive& Ar );
	void Export( FOutputDevice& Out, const char* FileType, int Indent );

	// UPrimitive interface.
	UBOOL PointCheck
	(
		FCheckResult	&Result,
		AActor			*Owner,
		FVector			Location,
		FVector			Extent,
		DWORD           ExtraNodeFlags
	);
	UBOOL LineCheck
	(
		FCheckResult	&Result,
		AActor			*Owner,
		FVector			End,
		FVector			Start,
		FVector			Extent,
		DWORD           ExtraNodeFlags
	);
	FBox GetCollisionBoundingBox( const AActor *Owner ) const;
	FBox GetRenderBoundingBox( const AActor* Owner, UBOOL Exact ) const;

	// UModel interface.
	void AllocDatabases( UBOOL AllocPolys );
	void Modify();
	void BuildBound();
	void Transform( ABrush* Owner );
	void EmptyModel( INT EmptySurfInfo, INT EmptyPolys );
	void ShrinkModel();
	UBOOL PotentiallyVisible( INT iLeaf1, INT iLeaf2 );
	DWORD GetKhgCaps();

	// UModel collision functions.
	typedef void (*PLANE_FILTER_CALLBACK )(UModel *Model, INT iNode, int Param);
	typedef void (*SPHERE_FILTER_CALLBACK)(UModel *Model, INT iNode, int IsBack, int Outside, int Param);
	FPointRegion PointRegion( AZoneInfo* Zone, FVector Location ) const;
	FLOAT FindNearestVertex
	(
		const FVector	&SourcePoint,
		FVector			&DestPoint,
		FLOAT			MinRadius,
		INT				&pVertex
	) const;
	void PrecomputeSphereFilter
	(
		const FPlane	&Sphere
	);
	FLightMapIndex* GetLightMapIndex( INT iSurf )
	{
		guard(UModel::GetLightMapIndex);
		if( iSurf == INDEX_NONE ) return NULL;
		FBspSurf& Surf = Surfs->Element(iSurf);
		if( Surf.iLightMap==INDEX_NONE || !LightMap.Num() ) return NULL;
		return &LightMap(Surf.iLightMap);
		unguard;
	}
};

/*----------------------------------------------------------------------------
	The End.
----------------------------------------------------------------------------*/
#pragma pack(pop) // KHG
