/*===============================================================================
	UnCache.h: Unreal fast memory cache support.
	Copyright 1997 Epic MegaGames, Inc. This software is a trade secret.

	Revision history:
		* Created by Tim Sweeney.
===============================================================================*/

// Default 2: walk the cache item list every second engine tick (the Time counter
// still advances every tick). -DKHG_CACHE_TICK_INTERVAL=1 is the A/B build
// value; release has no live override.
#ifndef KHG_CACHE_TICK_INTERVAL
#define KHG_CACHE_TICK_INTERVAL 2
#endif

// 1 = Get/Create/Tick/Flush serialize on the cache mutex, which lets render
// workers use the cache (the mesh-frame job does). 0 = the original lock-free
// single-thread cache, for a build that turns the worker pool off.
#ifndef KHG_CACHE_THREADSAFE
#define KHG_CACHE_THREADSAFE 1
#endif

// Bucket-local concurrency: Get/Unlock take one shard; the rare structural
// operations (Create/Flush/Tick/CheckState) take all shards in ascending order.
#ifndef KHG_CACHE_SHARDS
#define KHG_CACHE_SHARDS 64
#endif

#if KHG_CACHE_THREADSAFE
#include <mutex>
#endif

/*-----------------------------------------------------------------------------
	FMemCache.
-----------------------------------------------------------------------------*/

//
// Memory cache.
//
class CORE_API FMemCache
{
public:
	//////////////////////
	// Public interface //
	//////////////////////

	// Information about a cache item.
	class CORE_API FCacheItem
	{
	public:
		friend class FMemCache;
		// Defined after FMemCache (it needs UnlockItem). The owning cache
		// decrements Cost under the item's shard lock.
		void Unlock();
		QWORD GetId()
		{
			return Id;
		}
		BYTE* GetData()
		{
			return Data;
		}
		INT GetSize()
		{
			debug(LinearNext);
			return LinearNext->Data - Data;
		}
		BYTE GetExtra()
		{
			return Extra;
		}
		void SetExtra( BYTE B )
		{
			Extra = B;
		}
		typedef _WORD TCacheTime;
	private:
		// Private variables: Note 32-byte alignment.
		QWORD		Id;				// This item's cache id, 0=unused.
		BYTE*		Data;			// Pointer to the item's data.
		TCacheTime	Time;			// Last Get() time.
		BYTE		Segment;		// Number of the segment this item resides in.
		BYTE		Extra;			// Extra space for use.
		INT			Cost;			// Cost to flush this item.
		FCacheItem*	LinearNext;		// Next cache item in linear list, or NULL if last.
		FCacheItem*	LinearPrev;		// Previous cache item in linear list, or NULL if first.
		FCacheItem*	HashNext;		// Next cache item in hash table, or NULL if last.
		FMemCache*	Owner;			// cache that owns this item (for shard Unlock)
	};

	// FMemCache interface.
	FMemCache() {Initialized=0; TickInterval=KHG_CACHE_TICK_INTERVAL; TickSkip=0;}
    void Init( INT BytesToAllocate, INT MaxItems, void* Start=NULL, INT SegSize=0 );
	void Exit( INT FreeMemory );
	void Flush( QWORD Id=0, DWORD Mask=~0, UBOOL IgnoreLocked=0 );
	BYTE* Create( QWORD Id, FCacheItem *&Item, INT CreateSize, INT Alignment=DEFAULT_ALIGNMENT, INT SafetyPad=0 );
	void Tick();
	void CheckState();
	UBOOL Exec( const char* Cmd, FOutputDevice* Out=GSystem );
	void Status( char* Msg );
	INT GetTime() {return Time;}

	// FMemCache inlines.
	DWORD GHash( DWORD Val )
	{
		return (Val ^ (Val>>12) ^ (Val>>24)) & (HASH_COUNT-1);
	}
	BYTE* Get( QWORD Id, FCacheItem*& Item, INT Alignment=DEFAULT_ALIGNMENT )
	{	
		guardSlow(FMemCache::Get);
		DWORD Hash = GHash( (DWORD)Id );
#if KHG_CACHE_THREADSAFE
		std::lock_guard<std::recursive_mutex> CacheLock( CacheShards[Hash & (KHG_CACHE_SHARDS-1)] );
#endif
		clockSlow(GetCycles);
		NumGets++;
		for( FCacheItem* HashItem=HashItems[Hash]; HashItem; HashItem=HashItem->HashNext )
		{
			if( HashItem->Id == Id )
			{
				// Set the item, lock it, and return its data.
				Item            = HashItem;
				HashItem->Owner = this;
				HashItem->Time  = Time;
				HashItem->Cost += COST_INFINITE;
				unclockSlow(GetCycles);
				return Align( HashItem->Data, Alignment );
			}
		}
		unclockSlow(GetCycles);
		return NULL;
		unguardSlow;
	}

#if KHG_CACHE_THREADSAFE
	// Decrement Cost under the item's bucket shard. Called by
	// FCacheItem::Unlock after the caller is done with the data.
	void UnlockItem( FCacheItem* Item );
#endif

private:
	// Constants.
	enum {COST_INFINITE=0x1000000};
	enum {HASH_COUNT=16384};
	enum {IGNORE_SIZE=256};

	// Variables.
	INT Initialized;
	INT Time;
	INT TickInterval;	// 1 = original every-tick traversal; >1 = throttled walk (default 2).
	INT TickSkip;

	// Stats.
	INT NumGets,NumCreates,CreateCycles,GetCycles,TickCycles;
	INT ItemsFresh,ItemsStale,ItemsTotal,ItemGaps;
	INT MemFresh,MemStale,MemTotal;

	// Linked list of item associated with cache memory, linked via LinearNext and
	// LinearPrev order of memory.
	void*       ItemMemory;
	FCacheItem* CacheItems;
	FCacheItem* LastItem;
	void CreateNewFreeSpace( BYTE* Start, BYTE* End, FCacheItem* Prev, FCacheItem* Next, INT Segment );

	// First item in unused item list (these items are not associated with cache
	// memory). Linked via LinearNext in FIFO order.
	FCacheItem* UnusedItems;

	// The hash table.
	FCacheItem* HashItems[HASH_COUNT];
	void Unhash( QWORD Id )
	{
		for( FCacheItem** PrevLink=&HashItems[GHash(Id)]; *PrevLink; PrevLink=&(*PrevLink)->HashNext )
		{
			if( (*PrevLink)->Id == Id )
			{
				*PrevLink = (*PrevLink)->HashNext;
				return;
			}
		}
		appErrorf( "%s", "Unhashed item" );
	}

	// Merging items.
	FCacheItem* MergeWithNext( FCacheItem* First );

	// Flushing individual items.
	FCacheItem* FlushItem( FCacheItem* Item, UBOOL IgnoreLocked=0 );

	// Original memory allocations.
	FCacheItem *UnusedItemMemory;
	BYTE       *CacheMemory;

#if KHG_CACHE_THREADSAFE
	// Get/Unlock take one bucket shard. Create/Flush/Tick/CheckState take all
	// shards in ascending order. Recursive so the out-of-space error path can
	// call Exec() while Create() still owns all shards.
	std::recursive_mutex CacheShards[KHG_CACHE_SHARDS];

	struct FAllShardLock
	{
		std::unique_lock<std::recursive_mutex> Locks[KHG_CACHE_SHARDS];
		explicit FAllShardLock( FMemCache& C )
		{
			for( INT i=0; i<KHG_CACHE_SHARDS; i++ )
				Locks[i] = std::unique_lock<std::recursive_mutex>( C.CacheShards[i] );
		}
	};
#endif

	// State checking.
	void ConditionalCheckState()
	{
#if CHECK_ALL || defined(_DEBUG)
		CheckState();
#endif
	}
	friend class FCacheItem;
};

#if KHG_CACHE_THREADSAFE
inline void FMemCache::FCacheItem::Unlock()
{
#if CHECK_ALL
	if( this == NULL )
		appError( "Unlock: Null cache item" );
	if( Cost < COST_INFINITE )
		appErrorf( "Unlock: Item %08X.%08X is not locked", (DWORD)(Id>>32), (DWORD)Id );
#endif
	if( Owner )
	{
		Owner->UnlockItem( this );
		return;
	}
	Cost -= COST_INFINITE;
}
#else
inline void FMemCache::FCacheItem::Unlock()
{
#if CHECK_ALL
	if( this == NULL )
		appError( "Unlock: Null cache item" );
	if( Cost < COST_INFINITE )
		appErrorf( "Unlock: Item %08X.%08X is not locked", (DWORD)(Id>>32), (DWORD)Id );
#endif
	Cost -= COST_INFINITE;
}
#endif

// Global scope.
typedef FMemCache::FCacheItem FCacheItem;

/*-----------------------------------------------------------------------------
	The End.
-----------------------------------------------------------------------------*/
