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
	char name[MAX_CHARNAME]; // 플레이어 이름
	int pos; // 현재 보드 위치
	int credit; // 학점
	int energy; // 에너지
	int flag_graduated; // 졸업 여부
	
	int inExperiment; // 실험 진행 여부
	int experimentGoal; // 실험 성공 기준 주사위 값

} smm_player_t;


smm_player_t *smm_players;


void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void generatePlayers(int n, int initEnergy); //generate a new player
void printPlayerStatus(void); //print all player status at the beginning of each turn
int isGraduated(void);
void printGrades(int player); //print grade history of the player
float calcAverageGrade(int player); //calculate average grade of the player


//function prototypes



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
         
         default:
            score = 1.7; //Cminus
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
		printf("No grade history yet.\n"); // 아직 수강한 강의가 없는 경우
		return;
	}
	
	printf("grade history of player %i : \n",player); // 성적 출력 시작 문구
	
	for (i=0; i<gradeCount;i++)
	{
		void *ptr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
		
		int grade = smmObj_getObjectGrade(ptr);
		int credit = smmObj_getObjectCredit(ptr);
		
		printf(" %s | credit: %d | grade: %s\n", smmObj_getObjectName(ptr),
		credit, smmObj_getGradeName(grade)); // 강의 이름, 학점, 성적 등급을 한 줄로 출력
	}
}

void* findGrade(int player, char *lectureName) //find the grade from the player's grade history
{
	int size = smmdb_len(LISTNO_OFFSET_GRADE+player);
	int i;
	
	for(i=0; i<size; i++)
	{
		void *ptr = smmdb_getData(LISTNO_OFFSET_GRADE+player, i);
		if (strcmp(smmObj_getObjectName(ptr), lectureName) == 0) // 저장된 강의 이름과 비교 대상 이름이 같은지 확인
		{
			return ptr;
			// 이미 수강한 강의인 경우 해당 성적 포인터 반환
		}
	}
	
	return NULL;
}

int isGraduated(void) //check if any player is graduated
{
	int i;
	for(i=0; i<smm_player_nr; i++) // 모든 플레이어의 졸업 여부 검사
	{
		if (smm_players[i].flag_graduated == 1) // 이부분 만족하면 졸업 플레이어 존재
			return 1;
		
	}
	
	return 0; // 아직 졸업한 플레이어가 없는 경우
}


void goForward(int player, int step)
{
	int i;
	void *ptr;
	
	//player_pos[player] = player_pos[player] + step;
	ptr = smmdb_getData(LISTNO_NODE, smm_players[player].pos);
	printf(" start from %i(%s) (%i)\n", smm_players[player].pos, 
	smmObj_getObjectName(ptr), step); // 이동 시작 위치 정보 출력
	
	for(i=0; i<step; i++)
	{
		smm_players[player].pos = (smm_players[player].pos + 1)%smm_board_nr;
		ptr = smmdb_getData(LISTNO_NODE, smm_players[player].pos);
		printf(" => moved to %i(%s)\n", smm_players[player].pos, 
		smmObj_getObjectName(ptr)); // 이동 경로 출력
		
		if (smmObj_getObjectType(ptr) == SMMNODE_TYPE_HOME && i != step -1) // Home을 지나간경우에만 에너지 보충, 도착은 actionNode에서 
		{
			int homePassingEnergy = smmObj_getObjectEnergy(ptr);
			smm_players[player].energy += homePassingEnergy;
			
			printf(" Home passed : energy +%d -> now : %d\n",
			homePassingEnergy, smm_players[player].energy);
		}
	}
}

void printPlayerStatus(void) // 턴 시작 시 모든 플레이어 상태 출력하는 함수
{
	int i;
	for (i=0; i<smm_player_nr; i++)
	{
		void *ptr = smmdb_getData(LISTNO_NODE, smm_players[i].pos);
		char *answer;
		
		if (smm_players[i].inExperiment) // 실험 중 상태를 yes, no 문자열로 변환
    		answer = "YES";
		else
    		answer = "NO";
    		
    	// 플레이어 상태 출력	( 위치, 학점, 에너지, 실험중 여부)
		printf("%s - position: %i (node name: %s), credit: %i, energy: %i, inExperiment: %s\n", 
		smm_players[i].name, smm_players[i].pos, smmObj_getObjectName(ptr),
		 smm_players[i].credit, smm_players[i].energy, answer);
	}
	
}

void generatePlayers(int n, int initEnergy) //generate a new player
{
	int i;
	
	smm_players = (smm_player_t*)malloc(n*sizeof(smm_player_t)); 
	
	for (i=0; i<n; i++)
	{
		smm_players[i].pos = 0; // 집은 0
		smm_players[i].credit = 0; // 초기 학점 0
		smm_players[i].energy = initEnergy; // 초기 에너지는 집 노드의 에너지 값 
		smm_players[i].flag_graduated = 0; // 아직 졸업하지 않은 상태
		smm_players[i].inExperiment = 0; // 실험 중 상태 아님
		smm_players[i].experimentGoal = 0; // 실험 중 상태 아님
		
		printf("input %i-th player name: ",i); // 플레이어 이름 입력
		scanf("%s", &smm_players[i].name[0]);
		fflush(stdin);
		
	}
}


int rolldie(int player)
{
    char c;

    while(1)
    {
    printf(" Press any key to roll a die (press 'g' to see grade): "); // 주사위를 굴리거나 성적을 확인하라는 안내 메세지
    scanf(" %c", &c);
    
    
       
    if (c == 'g' || c == 'G') // g나 G가 입력 되었을 땐 성적 히스토리 출력
    {
        printGrades(player); // 해당 플레이어의 성적 히스토리
        printf("\n");
        continue;
	}
// printgrade 실현
    
    return (rand()%MAX_DIE + 1);
	}
}





//action code when a player stays at a node

void actionNode(int player)
{
	void *ptr = smmdb_getData(LISTNO_NODE, smm_players[player].pos);
	int type = smmObj_getObjectType(ptr);
	int credit = smmObj_getObjectCredit(ptr);
	int energy = smmObj_getObjectEnergy(ptr);
	
	printf("--> player%i pos : %i, type: %s, credit: %i, energy: %i\n",
	player, smm_players[player].pos, smmObj_getTypeName(type), 
	smm_players[player].credit, smm_players[player].energy);
	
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
					while (getchar() != '\n'); 
					
					if (choice == 1) // 수강하겠다고 선택 경우
					{
						smm_players[player].credit += credit;
    					smm_players[player].energy -= energy;
    					
    					grade = rand()%SMMNODE_MAX_GRADE; // 성적 랜덤 생성
    					
						gradePtr = smmObj_genObject(smmObj_getObjectName(ptr), 
						SMMNODE_OBJTYPE_GRADE, type, credit, energy, grade);
						
						smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
						
						printf(" %s completed. credit +%d, energy -%d\n", //강의 수강 완료
						smmObj_getObjectName(ptr), credit, energy);
					}
					else if (choice == 2) // 수강 선택 안하는 경우
					{
						printf(" Drop.\n"); // 드롭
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
    		printf(" Energy %i -> now %i\n", energy, smm_players[player].energy); // 에너지 변화 출력
			break;
    		
    	case SMMNODE_TYPE_LABORATORY: // 실험실에 도착한 경우
    		
    		if(smm_players[player].inExperiment)
    		{
    			printf("Player%i is in experiment at LAB.\n", player); // 플레이어가 실험실 내에 있음
			}
			else
			{
				printf("LAB (not in experiment).\n"); // 플레이어가 실험 중 상태가 아닌 경우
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
				smm_players[player].experimentGoal = (rand()%MAX_DIE) +1; // 실험 성공 기준값 설정ㅇ
				smm_players[player].pos = labIndex; // 플레이어 lab 이동
				
				printf(" experiment starts! "); // 실험 시작 안내 문구
			}
    		break;
    	}
    		
    	case SMMNODE_TYPE_FOODCHANCE:
    	{
    		if (smm_food_nr > 0)
    		{
    			int foodCardIndex = rand()%smm_food_nr; // 음식 카드 중 하나 랜덤 선택
    			void *foodCardPtr = smmdb_getData(LISTNO_FOODCARD, foodCardIndex);
    			int energyChange = smmObj_getObjectEnergy(foodCardPtr);
    			
    			smm_players[player].energy += energyChange; // 플레이어 에너지 음식 효과 적용
    			
    			printf(" foodchance: %s (%+i energy) -> now %i\n",
				smmObj_getObjectName(foodCardPtr), energyChange, 
				smm_players[player].energy); // 음식 이름과 에너지 변화 출력
			}
    		break;
    	}
    		
    	case SMMNODE_TYPE_FESTIVAL:
    		{
    			if (smm_festival_nr > 0)
    			{
    				int festivalCardIndex = rand()% smm_festival_nr; // 축제 카드 랜덤 선택
    				void *festivalCardPtr = smmdb_getData(LISTNO_FESTCARD, festivalCardIndex);
    				
    				printf(" festival mission: %s\n", smmObj_getObjectName(festivalCardPtr)); // 축제 미션 내용 출력
				}
			break;
			}
    		
    	
        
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
    	// 파일 열지 못한 경우 에러 메세지 출력
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }
    
    // 보드 설정 파일에서 한 줄씩 읽어 노드 정보 생성
    // name: 노드 이름, type: 노드 타입, credit: 학점, energy: 에너지 변화량
    printf("Reading board component......\n");
    while (fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set, 배열은 &안붙이고 그대로
    {
        //store the parameter set
        void* ptr;
        printf("%s %i %i %i\n", name, type, credit, energy); // 읽어온 노드 정보 출력
        ptr = smmObj_genObject(name, SMMNODE_OBJTYPE_BOARD,type, 
		credit, energy, 0);
		smmdb_addTail(LISTNO_NODE, ptr); // 생성된 노드를 보드 노드 리스트에 추가
        smm_board_nr = smmdb_len(LISTNO_NODE); // 현재 보드 노드 개수 갱신
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", smm_board_nr); // 최종 보드 노드 개수 출력
    
    
    

    //2. food card config : 음식 카드 설정 파일 읽기
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
    	//음식 카드 파일 열기 실패 시 에러 문구 출력
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }
    
    printf("\n\nReading food card component......\n"); // 음식 카드 파일 읽기
    while (1) //read a food parameter set
    {
    	int readCount = fscanf(fp, "%s %i", name, &energy); // 카드 이름과 에너지 변화량 읽음
       	if (readCount == 2)
       	{
    	//store the parameter set
    	
    	void *foodPtr; // 음식 카드 객체 생성
    	
    	foodPtr = smmObj_genObject(name, SMMNODE_OBJTYPE_FOOD, 0, 0, energy, 0);
          
        smmdb_addTail(LISTNO_FOODCARD, foodPtr); // 음식 카드 리스트에 추가
        smm_food_nr = smmdb_len(LISTNO_FOODCARD); // 현재 음식 카드 개수 갱신
          
        printf(" foodcard : %s %+i\n", name, energy); // 읽은 음식 카드 정보 출력
		}
		else
		{
			break;
		}
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", smm_food_nr); // 총 음식 카드 개수 출력

    
    
    //3. festival card config 
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
    	// 축제 카드 설정 파일 열기 실패 시 에러 출력 후 종료
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }
    
    // 축제 카드 파일을 끝까지 읽기
    printf("\n\nReading festival card component......\n");
    while (1) //read a festival card string
    {
    	int readCount = fscanf(fp, "%s", name);
    	
    	if (readCount == 1)
    	{
    		void *festPtr; // 축제 카드 객체 생성
    		// store the parameter set
    		
    		festPtr = smmObj_genObject(name, SMMNODE_OBJTYPE_FEST, 0, 0, 0, 0);
          
          	smmdb_addTail(LISTNO_FESTCARD, festPtr); // 축제 카드 리스트에 추가
          	smm_festival_nr = smmdb_len(LISTNO_FESTCARD); // 현재 축제 카드 개수 갱신
          
          	printf(" festcard: %s\n", name); // 읽은 축제 카드 정보 출력
		}
		else
		{
			break;
		}
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", smm_festival_nr); // 총 축제 카드 개수 출력
    


    //2. Player configuration ---------------------------------------------------------------------------------
    
    do
    {
        //input player number to player_nr
        printf("input the player number: "); // 플레이어 수 입력
        scanf("%i", &smm_player_nr);
        fflush(stdin);
        
        if (smm_player_nr <= 0 || smm_player_nr > MAX_PLAYER)
        	printf("invalid player number!\n"); // 유효하지 않음 문구 출력
    }
    while (smm_player_nr <= 0 || smm_player_nr > MAX_PLAYER);
    
    
    generatePlayers(smm_player_nr,
	smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE,0)));
    
    
    turn = 0;

    
    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated? // 졸업한 플레이어가 없을 때까지 반복ㄱ
    {
        int die_result; // 주사위 결과 저장 변수
        
    
        
        //4-1. initial printing
        printPlayerStatus(); // 턴 시작 시 모든 플레이어 상태 출력
        
        if (smm_players[turn].inExperiment == 1) // 현재 턴 플레이어가 실험중인 상태인지 확인
        {
        	void *nodePtr = smmdb_getData(LISTNO_NODE, smm_players[turn].pos); // 현재 플레이어 위치 노드 정보 가져오기
        	
        	if (smmObj_getObjectType(nodePtr) == SMMNODE_TYPE_LABORATORY)
        	{
        		int cost = smmObj_getObjectEnergy(nodePtr);
        		smm_players[turn].energy -= cost; // 에너지 차감( 음수 가능)
        		
        		printf("*EXPERIMENT* %s tries experiment (cost : %d). threshold=%d\n",
				smm_players[turn].name, cost, smm_players[turn].experimentGoal); // 실험 시도 메세지
				
				die_result = rolldie(turn); // 실험 성공 실패 여부 주사위 굴림
				
				if (die_result >= smm_players[turn].experimentGoal)
				{
					smm_players[turn].inExperiment = 0;
					printf("experiment success! (die=%d) -> experiment ends!\n", die_result);
				} // 주사위가 기준 값 이상이면 성공
				else
				{
					printf("experiment fail! (die=%d) -> stay in lab, cannot move.\n", die_result);
				} // 기준값 이상 아니면 실패 문구 출력
				
				turn = (turn +1) % smm_player_nr; // 다음 플레이어 턴으로 넘김
				continue;
			}
		}
        
        //4-2. die rolling (if not in experiment)
        die_result = rolldie(turn); // 실험중이 아닐 경우 주사위 굴림
        
        //4-3. go forward
        goForward(turn, die_result); // 주사위 결과 만큼 보드 위에서 이동
		//pos = pos + 2;
	
		
		
		//4-4. take action at the destination node of the board
        actionNode(turn); // 도착한 노드에서 행동 수행
        
        //4-5. next turn
        
        turn = (turn + 1)%smm_player_nr; // 다음 플레이어 턴으로 전환
    }
	
	
	free(smm_players);
	
	system("PAUSE");
    return 0;
}
