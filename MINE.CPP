#define BOOL	int
#define TRUE	1
#define FALSE	0

#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#include "mine.h"

/*
 *  CMine
 */

CMine::CMine()
{
	m_nNeighbourBombs = 0;
	m_bIsBomb = FALSE;
	m_bIsUncovered = FALSE;
	m_bIsMarked = FALSE;

}

/*
 *  CField
 */

CField::~CField()
{
	if( m_pMines )
		delete m_pMines;
}

BOOL CField::Create( const int nWidth, const int nHeight, const int nNumOfBombs )
{
	m_nWidth = nWidth;
	m_nHeight = nHeight;
	m_nNumOfBombs = nNumOfBombs;
	m_nNumOfHidden = nNumOfBombs;
	m_nFound = 0;
	m_pMines = new CMine[nWidth*nHeight];
	m_bExploded = FALSE;

	RandomizeBombs();

	CMine *pMine, *pNeighbour;

	// Umgebung checken
	for( int nX=0; nX < nWidth; nX++ )
		for( int nY=0; nY < nHeight; nY++ )
		{
			pMine = GetXY( nX, nY );
			if( !pMine->IsBomb() )
			{
				// alle Nachbarn checken
				for( int nNeY=nY-1; nNeY-nY <= 1; nNeY++ )
					for( int nNeX=nX-1; nNeX-nX <=1; nNeX++ )
					{
						// nicht nX, nY selbst
						// Nachbar im Feld
						// Nachbar im Feld
						if( !(nNeX == nX && nNeY == nY)
							&& (pNeighbour = GetXY( nNeX, nNeY ))
							&& (pNeighbour->IsBomb()) )
	
							pMine->IncNeighbourBombs();
					}
			}
		}
		
	return TRUE;
}

BOOL CField::Reset( const int nWidth, const int nHeight, 
	const int nNumOfBombs )
{
	delete m_pMines;
	return Create( nWidth, nHeight, nNumOfBombs );
}
			
CMine* CField::GetXY( const int nX, const int nY )
{
	if( nX < 0 || nY < 0 || nX >= m_nWidth || nY >= m_nHeight )
		return NULL;
	else
		return &m_pMines[nY*m_nWidth+nX];
}

void CField::RandomizeBombs()
{
   /* Seed the random-number generator with current time so that
 	* the numbers will be different every time we run.
	*/
	srand( (unsigned)time( NULL ) );

	int nBombPos;
	for( int i = 0; i < m_nNumOfBombs; i++ )
	{
		do
		{
			nBombPos = rand()/(RAND_MAX/(m_nWidth*m_nHeight));
		}
		while( m_pMines[nBombPos].IsBomb() );
		
		m_pMines[nBombPos].SetToBomb();
	}
}

BOOL CField::Uncover( const int nX, const int nY)
{
	if( nX < 0 || nY < 0 || nX >= m_nWidth || nY >= m_nHeight )
		return FALSE;
		
	CMine* pMine = GetXY(nX, nY);
	if(pMine->IsUncovered())
		return (pMine->IsBomb());
		
	pMine->Uncover();
	
	if(pMine->GetNumOfNeighbourBombs() == 0)
	{
		for( int nNeY=nY-1; nNeY-nY <= 1; nNeY++ )
			for( int nNeX=nX-1; nNeX-nX <=1; nNeX++ )
			{
				// nicht nX, nY selbst
				if(!(nNeX == nX && nNeY == nY))
					Uncover(nNeX,nNeY);
			}
	}
				
	return (pMine->IsBomb());
}

BOOL CField::ToogleMark( const int nX, const int nY )
{
	CMine* pMine = GetXY(nX, nY);
	if(pMine->IsMarked())
	{
		// Markierung aufheben
		pMine->ToogleMark();
		m_nNumOfHidden++;
		if(pMine->IsBomb())
			m_nFound--;
		return TRUE;
	}
	else if(GetNumOfHidden() > 0)
	{
		pMine->ToogleMark();
		m_nNumOfHidden--;
		if(pMine->IsBomb())
			m_nFound++;
		return TRUE;
	}
	return FALSE;
}

void CField::UncoverAll()
{
	CMine *pMine;
	for( int nY=0; nY < m_nHeight; nY++ )
	{
		for( int nX=0; nX < m_nWidth; nX++ )
		{
			pMine = GetXY(nX, nY);
			pMine->Uncover();
		}
	}
}

#ifdef _DOS
void CField::DisplayCharMode()
{
 	CMine* pMine;

	printf("%s\n\n", "Ausgabe des Spielfeldes..,");
	
	int nX, nY;
	for( nX=0; nX < m_nWidth; nX++ )
	{
		for( nY=0; nY < m_nHeight; nY++ )
		{
			pMine = GetXY(nX, nY);
			if( pMine->IsBomb() )
				printf("%s","*");
			else if( pMine->GetNumOfNeighbourBombs() == 0 )
				printf("%s"," ");
			else
				printf("%u",pMine->GetNumOfNeighbourBombs());
		}
		printf("\n");
	}
	printf("\n");
}
#endif

#ifdef _DOS
void main()
{
	int nW = 16, nH = 16, nBombs = 40;
	CField field;
	
	if(!field.Create( nW, nH, nBombs ))
		printf("%s\n", "Fehler beim Erstellen des Feldes !");
	
	field.DisplayCharMode();
}
#endif
		