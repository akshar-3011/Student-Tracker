# Student Tracker — System Architecture

## Overview

The Student Tracker system follows a simple client-server architecture.

Frontend communicates with the backend server using HTTP requests.

Backend processes requests and stores data in JSON files.

---

# High-Level Architecture

Browser (Frontend)
        |
        | HTTP Request
        v
C Backend Server
        |
        | API Routes
        v
Service Layer
        |
        v
File Storage (JSON)

---

# Components

## 1. Frontend

Technologies:
- HTML
- CSS
- JavaScript

Responsibilities:
- User interface
- Sending API requests
- Displaying student data

---

## 2. Backend

Technology:
- C Language

Responsibilities:
- HTTP server
- Request routing
- Business logic
- Data handling

Example API endpoints:

GET /students  
GET /planner  
GET /marks  

---

## 3. Storage

Data will initially be stored using JSON files.

Example:

students.json  
tasks.json  
marks.json

Storage responsibilities:
- Read data
- Write data
- Update records