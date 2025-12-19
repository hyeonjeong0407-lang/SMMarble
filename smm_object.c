//
//  smm_node.c
//  SMMarble
//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>
#include <stdlib.h>

#define MAX_NODENR      100
#define MAX_NODETYPE    7






#define GRADE_Aplus       0
#define GRADE_A0          1
#define GRADE_Aminus      2
#define GRADE_Bplus       3
#define GRADE_B0          4
#define GRADE_Bminus      5
#define GRADE_Cplus       6
#define GRADE_C0          7
#define GRADE_Cminus      8
#define GRADE_Dplus       9
#define GRADE_D0          10
#define GRADE_Dminus      11
#define GRADE_F           12



static char smmObj_nodeName[MAX_NODETYPE][MAX_CHARNAME] = {
	"lecture",
	"restaurant",
	"laboratory",
	"home",
	"gotoLab",
	"foodChance",
	"festival"
};

static char smmObj_gradeName[SMMNODE_MAX_GRADE][MAX_CHARNAME] = {
	"Aplus",
	"A0",
	"Aminus",
	"Bplus",
	"B0",
	"Bminus",
	"Cplus",
	"C0",
	"Cminus",
	"Dplus",
	"D0",
	"Dminus",
	"F"
};

//structure type definition
static int smmObj_nodeNr=0;


typedef struct {
	char name[MAX_CHARNAME];
	int objType;
	int type;
	int credit;
	int energy;
	int grade;
	
}smmObj_object_t;//형식은 _t를 규칙으로 함을 의미

// structure instance array definition







//object generation
void* smmObj_genObject(char* name, int objType, int type, int credit, int energy, int grade)
{	
	smmObj_object_t* ptr;
	ptr = (smmObj_object_t*)malloc(sizeof(smmObj_object_t));
	
	strcpy(ptr->name, name);
	ptr->type = type;
	ptr->objType = objType;
	ptr->credit = credit;
	ptr->energy = energy;
	ptr->grade = grade;

    return ((void*)ptr);
}



//member retrieving
char* smmObj_getObjectName(void *ptr) // 이름
{
	smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
	
	return(objPtr->name);
	
}
int smmObj_getObjectType(void *ptr) //타입
{
	smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
	return(objPtr->type);
	
}

int smmObj_getObjectobjType(void *ptr)
{
	smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
	return(objPtr->objType);
	
}

int smmObj_getObjectGrade(void *ptr) //성적
{
	smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
	return(objPtr->grade);
	
}

int smmObj_getObjectCredit(void *ptr) // 학점
{
	smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
	
	return(objPtr-> credit);
	
}



int smmObj_getObjectEnergy(void *ptr) //에너지
{
	smmObj_object_t* objPtr = (smmObj_object_t*)ptr;
	return(objPtr->energy);
	
}

char* smmObj_getTypeName(int type) // 타입 이름
{
	return smmObj_nodeName[type];
	
}

#if 0
char* smmObj_getGradeName(smmGrade_e grade) // 과목 이름
{
    return smmGradeName[grade];
}
#endif
