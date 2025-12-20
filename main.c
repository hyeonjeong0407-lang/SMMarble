//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"


#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int smm_board_nr;
static int smm_food_nr;
static int smm_festival_nr;
static int smm_player_nr;



typedef struct {
	char name[MAX_CHARNAME];
	int pos;
	int credit;
	int energy;
	int flag_graduated;
	
	int inExperiment;
	int expThreshold;

} smm_player_t;


smm_player_t *smm_players;


void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void generatePlayers(int n, int initEnergy); //generate a new player
void printPlayerStatus(void); //print all player status at the beginning of each turn
int isGraduated(void);
void printGrades(int player); //print grade history of the player
float calcAverageGrade(int player); //calculate average grade of the player

#if 0
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
#endif

//function prototypes

#if 0
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
   int i;
   void *nodePtr = NULL;
   int energyCost = 0;
   int grade;
   void *gradePtr;
   
   // 1. 이미 수강한 강의인지 확인
   
   if (findGrade(player, lectureName) != NULL)
   {
      printf(" %s has already been taken.\n", lectureName);
      return(smmGrade)(-1);
   }
   
   // 2. 보드에서 해당 강의 노드 찾기
   for (i=0; i<smmm_boardMnr; i++);
   {
      void *ptr = smmdb_getObjectData(LISTNO_NODE,i);
      
      if (strcmp(smmObj_getObjectName(ptr), lectureName) == 0)
      {
         energyCost = smmObj_getObjectEnergy(ptr);
         break;
      }
   }
   
   //3. 에너지 충분하면 수강
   if(smm_players[player].energy >= energyCost)
   {
      
      smm_players[player].credit += credit;
      smm_players[player].energy -= energyCost;
      
      grade = rand()%9;
      
      gradePtr = smmObj_getObject(lectureName, SMMNODE_OBJTYPE_GRADE,
      SMMNODE_TYPE_LECTURE, credit, energyCost, grade);
      
      smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
      
      result = (smmGrade_e)grade;
   }   
   
   return result;
}
#endif

float calcAverageGrade(int player)
{
   int i;
   int gradeCount = smmdb_len(LISTNO_OFFSET_GRADE + player); // 수강한 강의 개수
   float sum = 0.0;
   int totalCredit = 0; // 들은 전체 학점의 합   
   if (gradeCount == 0)
      return 0.0;
   
   for (i=0;i<gradeCount;i++)
   {
      void *ptr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
      int grade = smmObj_getObjectGrade(ptr); 
      int credit = smmObj_getObjectCredit(ptr);
      
      float score = 0.0;
      
      switch (grade) // 강의 성적(A,A+등)을 숫자로 변환
      {
         case 0:
            score = 4.3; //Aplus
            break;
         
         case 1:
            score = 4.0; //A0
            break;
            
         case 2:
            score = 3.7; //Aminus
            break;
         
         case 3:
            score = 3.3; //Bplus
            break;
         
         case 4:
            score = 3.0; //B0
            break;
         
         case 5:
            score = 2.7; //Bminus
            break;
         
         case 6:
            score = 2.3; //Cplus
            break;
         
         case 7:
            score = 2.0; //C0
            break;
         
         case 8:
            score = 1.7; //Cminus
            break;
         
         case 9:
            score = 1.3; //Dplus
            break;
         
         case 10:
            score = 1.0; //D0
            break;
            
         case 11:
            score = 0.7; //Dminus
            break;
         
         default:
            score = 0.0; //F
            break;
   
      }
      
      sum += score * credit;
      totalCredit += credit;
   }
   
   if (totalCredit == 0)
      return 0.0;
   return sum/totalCredit;
}


void printGrades(int player)
{
	int i;
	int gradeCount;
	
	gradeCount = smmdb_len(LISTNO_OFFSET_GRADE + player);
	
	if (gradeCount == 0)
	{
		printf("No grade history yet."); // 
		return;
	}
	
	printf("grade history of player %i : \n",player);
	
	for (i=0; i<gradeCount;i++)
	{
		void *ptr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
		
		int grade = smmObj_getObjectGrade(ptr);
		int credit = smmObj_getObjectCredit(ptr);
		
		printf(" %s | credit: %d | grade: %s\n", smmObj_getObjectName(ptr),credit, smmObj_getGradeName(grade));
	}
}

void* findGrade(int player, char *lectureName) //find the grade from the player's grade history
{
	int size = smmdb_len(LISTNO_OFFSET_GRADE+player);
	int i;
	
	for(i=0; i<size; i++)
	{
		void *ptr = smmdb_getData(LISTNO_OFFSET_GRADE+player, i);
		if (strcmp(smmObj_getObjectName(ptr), lectureName) == 0)
		{
			return ptr;
		}
	}
	
	return NULL;
}

int isGraduated(void) //check if any player is graduated
{
	int i;
	for(i=0; i<smm_player_nr; i++)
	{
		if (smm_players[i].flag_graduated == 1)
			return 1;
		
	}
	
	return 0;
}


void goForward(int player, int step)
{
	int i;
	void *ptr;
	
	//player_pos[player] = player_pos[player] + step;
	ptr = smmdb_getData(LISTNO_NODE, smm_players[player].pos);
	printf(" start from %i(%s) (%i)\n", smm_players[player].pos, 
	smmObj_getObjectName(ptr), step);
	
	for(i=0; i<step; i++)
	{
		smm_players[player].pos = (smm_players[player].pos + 1)%smm_board_nr;
		ptr = smmdb_getData(LISTNO_NODE, smm_players[player].pos);
		printf(" => moved to %i(%s)\n", smm_players[player].pos, 
		smmObj_getObjectName(ptr));
		
		if (smmObj_getObjectType(ptr) == SMMNODE_TYPE_HOME && i != step -1) // Home을 지나간경우에만 에너지 보충, 도착은 actionNode에서 
		{
			int homePassingEnergy = smmObj_getObjectEnergy(ptr);
			smm_players[player].energy += homePassingEnergy;
			
			printf(" Home passed : energy +%d -> now : %d\n",
			homePassingEnergy, smm_players[player].energy);
		}
	}
}

void printPlayerStatus(void)
{
	int i;
	for (i=0; i<smm_player_nr; i++)
	{
		void *ptr = smmdb_getData(LISTNO_NODE, smm_players[i].pos);
		printf("%s - position: %i (node name: %s), credit: %i, energy: %i\n", 
		smm_players[i].name, smm_players[i].pos, smmObj_getObjectName(ptr),
		 smm_players[i].credit, smm_players[i].energy);
	}
	
}

void generatePlayers(int n, int initEnergy) //generate a new player
{
	int i;
	
	smm_players = (smm_player_t*)malloc(n*sizeof(smm_player_t));
	
	for (i=0; i<n; i++)
	{
		smm_players[i].pos = 0; // 집은 0
		smm_players[i].credit = 0;
		smm_players[i].energy = initEnergy;
		smm_players[i].flag_graduated = 0;
		smm_players[i].inExperiment = 0;
		smm_players[i].expThreshold = 0;
		
		printf("input %i-th player name: ",i);
		scanf("%s", &smm_players[i].name[0]);
		fflush(stdin);
		
	}
}


int rolldie(int player)
{
    char c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    fflush(stdin);
    

    if (c == 'g')
        printGrades(player);
// printgrade 실현
    
    return (rand()%MAX_DIE + 1);
}





//action code when a player stays at a node

void actionNode(int player)
{
	void *ptr = smmdb_getData(LISTNO_NODE, smm_players[player].pos);
	int type = smmObj_getObjectType(ptr);
	int credit = smmObj_getObjectCredit(ptr);
	int energy = smmObj_getObjectEnergy(ptr);
	int grade;
	void *gradePtr;
	
	printf("--> player%i pos : %i, type: %s, credit: %i, energy: %i\n",
	player, smm_players[player].pos, smmObj_getTypeName(type), credit, energy);
	
    switch(type)
    {
    	case SMMNODE_TYPE_LECTURE:
    		{
    		int credit = smmObj_getObjectCredit(ptr);
    		int energy = smmObj_getObjectEnergy(ptr);
    		int type = smmObj_getObjectType(ptr);
    		int grade;
    		void *gradePtr;
    		int choice;
    		
    		if(findGrade(player, smmObj_getObjectName(ptr)) == NULL) // 강의 수강 여부 확인
    		{
				if (smm_players[player].energy >= energy) // 에너지 부족하면 수강 불가능
				{
					printf("Do you want to take %s?\n", smmObj_getObjectName(ptr)); //강의를 수강할지 질문
					printf("1. Yes\n");
					printf("2. No\n");
					printf("enter 1 or 2: "); //1과 2중 고르도록
					scanf(" %d", &choice);
					
					if (choice == 1) // 수강하겠다고 선택 경우
					{
						smm_players[player].credit += credit;
    					smm_players[player].energy -= energy;
    					
    					grade = rand()%SMMNODE_MAX_GRADE; // 성적 랜덤 생성
    					
						gradePtr = smmObj_genObject(smmObj_getObjectName(ptr), 
						SMMNODE_OBJTYPE_GRADE, type, credit, energy, grade);
						
						smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
						
						printf("%s completed. credit +%d, energy -%d\n", //강의 수강 완료
						smmObj_getObjectName(ptr), credit, energy);
					}
					else if (choice == 2) // 수강 선택 안하는 경우
					{
						printf(" drop .\n");
					}
				}
				else // 에너지가 부족한 경우
				{
					printf(" Not enough energy -> cannot take this lecture \n");
				}
    		
    		
    		
    		}
    		else // 이미 수강한 강의인 경우
    		{
    			printf("Already taken.\n");
			}
    		break;
    		}
    		
    	case SMMNODE_TYPE_RESTAURANT:
    		smm_players[player].energy += energy;
    		printf(" Energy %i -> now %i\n", energy, smm_players[player].energy);
			break;
    		
    	case SMMNODE_TYPE_LABORATORY:
    		
    		if(smm_players[player].inExperiment)
    		{
    			printf("Player%i is in experiment at LAB.\n", player); // 플레이어가 실험실 내에 있음
			}
			else
			{
				printf("LAB (not in experiment).\n"); // 플레이어가 실험실에 없는 경우
			}
			
    		break;
    		
    	case SMMNODE_TYPE_HOME: //HOME에 도착했을 때
    		smm_players[player].energy += energy;
    		if(smm_players[player].credit >= GRADUATE_CREDIT)
    		{
    			smm_players[player].flag_graduated = 1;
    			printf(" %s is graduated !!! (credit = %i)\n",
				smm_players[player].name, smm_players[player].credit); // 졸업 요건 채움 -> 졸업
				
				printGrades(player);
				printf("Average: %f\n", calcAverageGrade(player));
			}
			else
			{
				printf(" Need %i more credits to graduate.\n",
				GRADUATE_CREDIT - smm_players[player].credit); // 아직 졸업 요건 채우지 못함.
			}
    		break;
    		
    	case SMMNODE_TYPE_GOTOLAB:
    		{
    		int i;
    		int labFound = 0; // lab 노드 발견 여부 (0: 못찾음, 1: 찾음)
    		int labIndex  = 0; // lab 노드의 위치
    	
    		for (i=0; i<smm_board_nr;i++) // lab 노드 찾기
    		{
    			void *node = smmdb_getData(LISTNO_NODE,i);
    			if (smmObj_getObjectType(node) == SMMNODE_TYPE_LABORATORY)
    			{
    				labIndex = i; // lab노드 인덱스 저장
    				labFound = 1; // lab 찾았음 의미
    				break;
				}
				
			}
			if (labFound)
			{
				smm_players[player].inExperiment = 1; // 실험중인 상태로 전환
				smm_players[player].expThreshold = (rand()%MAX_DIE) +1; // 실험 성공 기준값 설정ㅇ
				smm_players[player].pos = labIndex; // 플레이어 lab 이동
				
				printf(" experiment starts! ");
			}
    		break;
    	}
    		
    	case SMMNODE_TYPE_FOODCHANCE:
    	{
    		if (smm_food_nr > 0)
    		{
    			int foodCardIndex = rand()%smm_food_nr;
    			void *foodCardPtr = smmdb_getData(LISTNO_FOODCARD, foodCardIndex);
    			int energyChange = smmObj_getObjectEnergy(foodCardPtr);
    			
    			smm_players[player].energy += energyChange;
    			
    			printf(" foodchance: %s (%+i energy) -> now %i\n",
				smmObj_getObjectName(foodCardPtr), energyChange, smm_players[player].energy);
			}
    		break;
    	}
    		
    	case SMMNODE_TYPE_FESTIVAL:
    		{
    			if (smm_festival_nr > 0)
    			{
    				int festivalCardIndex = rand()% smm_festival_nr;
    				void *festivalCardPtr = smmdb_getData(LISTNO_FESTCARD, festivalCardIndex);
    				
    				printf(" festival mission: %s\n", smmObj_getObjectName(festivalCardPtr));
				}
			break;
			}
    		
    	
        //case lecture:
        default:
            break;
    }
}



int main(int argc, const char * argv[]) {
    
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;
    
    smm_board_nr = 0;
    smm_food_nr = 0;
    smm_festival_nr = 0;
    
    srand(time(NULL));
    
    
    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig 
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }
    
    printf("Reading board component......\n");
    while (fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set, 배열은 &안붙이고 그대로
    {
        //store the parameter set
        void* ptr;
        printf("%s %i %i %i\n", name, type, credit, energy);
        ptr = smmObj_genObject(name, SMMNODE_OBJTYPE_BOARD,type, 
		credit, energy, 0);
		smmdb_addTail(LISTNO_NODE, ptr);
        smm_board_nr = smmdb_len(LISTNO_NODE);
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", smm_board_nr);
    
    
    

    //2. food card config 
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }
    
    printf("\n\nReading food card component......\n");
    while (1) //read a food parameter set
    {
    	int readCount = fscanf(fp, "%s %i", name, &energy);
       	if (readCount == 2)
       	{
    	//store the parameter set
    	
    	void *foodPtr;
    	
    	foodPtr = smmObj_genObject(name, SMMNODE_OBJTYPE_FOOD, 0, 0, energy, 0);
          
        smmdb_addTail(LISTNO_FOODCARD, foodPtr);
        smm_food_nr = smmdb_len(LISTNO_FOODCARD);
          
        printf(" foodcard : %s %+i\n", name, energy);
		}
		else
		{
			break;
		}
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", smm_food_nr);

    
    
    //3. festival card config 
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }
    
    printf("\n\nReading festival card component......\n");
    while (1) //read a festival card string
    {
    	int readCount = fscanf(fp, "%s", name);
    	
    	if (readCount == 1)
    	{
    		void *festPtr;
    		// store the parameter set
    		
    		festPtr = smmObj_genObject(name, SMMNODE_OBJTYPE_FEST, 0, 0, 0, 0);
          
          	smmdb_addTail(LISTNO_FESTCARD, festPtr);
          	smm_festival_nr = smmdb_len(LISTNO_FESTCARD);
          
          	printf(" festcard: %s\n", name);
		}
		else
		{
			break;
		}
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", smm_festival_nr);
    


    //2. Player configuration ---------------------------------------------------------------------------------
    
    do
    {
        //input player number to player_nr
        printf("input the player number: ");
        scanf("%i", &smm_player_nr);
        fflush(stdin);
        
        if (smm_player_nr <= 0 || smm_player_nr > MAX_PLAYER)
        	printf("invalid player number!\n");
    }
    while (smm_player_nr <= 0 || smm_player_nr > MAX_PLAYER);
    
    
    generatePlayers(smm_player_nr,smmObj_getObjectEnergy(smmdb_getData(SMMNODE_OBJTYPE_BOARD,0)));
    
    
    turn = 0;

    
    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;
        
    
        
        //4-1. initial printing
        printPlayerStatus();
        
        if (smm_players[turn].inExperiment == 1)
        {
        	void *nodePtr = smmdb_getData(LISTNO_NODE, smm_players[turn].pos);
        	
        	if (smmObj_getObjectType(nodePtr) == SMMNODE_TYPE_LABORATORY)
        	{
        		int cost = smmObj_getObjectEnergy(nodePtr);
        		smm_players[turn].energy -= cost;
        		
        		printf("*EXPERIMENT* %s tries experiment (cost : %d). threshold=%d\n",
				smm_players[turn].name, cost, smm_players[turn].expThreshold);
				
				die_result = rolldie(turn);
				
				if (die_result >= smm_players[turn].expThreshold)
				{
					smm_players[turn].inExperiment = 0;
					printf("experiment success! (die=%d) -> experiment ends!\n", die_result);
				}
				else
				{
					printf("experiment fail! (die=%d) -> stay in lab, cannot move.\n", die_result);
				}
				
				turn = (turn +1) % smm_player_nr;
				continue;
			}
		}
        
        //4-2. die rolling (if not in experiment)
        die_result = rolldie(turn);
        
        //4-3. go forward
        goForward(turn, die_result);
		//pos = pos + 2;
	
		
		
		//4-4. take action at the destination node of the board
        actionNode(turn);
        
        //4-5. next turn
        
        turn = (turn + 1)%smm_player_nr;
    }
	
	
	free(smm_players);
	
	system("PAUSE");
    return 0;
}
